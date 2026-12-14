// Test infrastructure: Standalone Windows DIA diagnostic, invoked by editor_coverage_symbols.bat. It reads
// line/PDB attribution from an already built Editor image and does not run tests, record dynamic coverage
// or mutate program binaries.

// Standalone, read-only diagnostic for native coverage line attribution.
// Not part of the test executable or the Editor build. See editor_coverage_symbols.bat.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <dia2.h>
#include <wrl/client.h>
#include <oleauto.h>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sstream>

namespace {
using Microsoft::WRL::ComPtr;

// Convert failing DIA/COM HRESULTs into readable diagnostics rather than silently treating incomplete
// symbol queries as coverage.
void check(HRESULT result, const char* operation) {
    if (FAILED(result)) {
        std::ostringstream message;
        message << operation << " failed: 0x" << std::hex
                << static_cast<unsigned long>(result);
        throw std::runtime_error(message.str());
    }
}

// RAII starts COM's multithreaded apartment for DIA access and calls CoUninitialize on normal or
// exceptional scope exit.
struct ComScope {
    ComScope() { check(CoInitializeEx(nullptr, COINIT_MULTITHREADED), "CoInitializeEx"); }
    ~ComScope() { CoUninitialize(); }
};

// RAII loads the installed DIA DLL directly with LoadLibraryW and frees it afterward; no registration,
// registry mutation or system DLL replacement occurs.
struct Library {
    HMODULE module;
    explicit Library(const wchar_t* path) : module(LoadLibraryW(path)) {
        if (!module) {
            throw std::runtime_error("Cannot load DIA SDK DLL: " + std::to_string(GetLastError()));
        }
    }
    ~Library() { FreeLibrary(module); }
};

// Enumerates source-file and compilation-unit line records, reporting addresses/lengths; these are static
// symbol mappings, not counts of executed instructions.
void dump_file(IDiaSession* session, const wchar_t* name) {
    ComPtr<IDiaEnumSourceFiles> files;
    check(session->findFile(nullptr, name, nsFNameExt, files.GetAddressOf()), "findFile");
    if (!files) throw std::runtime_error("No source-file enumerator");
    ULONG fetched = 0;
    unsigned long long count = 0;
    for (;;) {
        ComPtr<IDiaSourceFile> file;
        const HRESULT next = files->Next(1, file.GetAddressOf(), &fetched);
        check(next, "source Next");
        if (next != S_OK || fetched != 1) break;

        BSTR path = nullptr;
        check(file->get_fileName(&path), "get_fileName");
        std::wcout << L"\nSOURCE " << (path ? path : L"") << L'\n';
        SysFreeString(path);

        ComPtr<IDiaEnumSymbols> compilands;
        check(file->get_compilands(compilands.GetAddressOf()), "get_compilands");
        if (!compilands) continue;
        for (;;) {
            ComPtr<IDiaSymbol> compiland;
            const HRESULT cn = compilands->Next(1, compiland.GetAddressOf(), &fetched);
            check(cn, "compiland Next");
            if (cn != S_OK || fetched != 1) break;
            BSTR compiland_name = nullptr;
            if (compiland->get_name(&compiland_name) == S_OK) {
                std::wcout << L"COMPILAND " << (compiland_name ? compiland_name : L"") << L'\n';
            }
            SysFreeString(compiland_name);

            ComPtr<IDiaEnumLineNumbers> lines;
            check(session->findLines(compiland.Get(), file.Get(), lines.GetAddressOf()), "findLines");
            if (!lines) continue;
            for (;;) {
                ComPtr<IDiaLineNumber> line;
                const HRESULT ln = lines->Next(1, line.GetAddressOf(), &fetched);
                check(ln, "line Next");
                if (ln != S_OK || fetched != 1) break;

                DWORD start = 0, end = 0, rva = 0, length = 0;
                if (line->get_lineNumber(&start) != S_OK ||
                    line->get_relativeVirtualAddress(&rva) != S_OK ||
                    line->get_length(&length) != S_OK) {
                    std::wcout << L"INCOMPLETE LINE RECORD\n";
                    continue;
                }
                line->get_lineNumberEnd(&end);
                BOOL statement = FALSE;
                const HRESULT statement_result = line->get_statement(&statement);
                std::wcout << L"line=" << std::dec << start
                           << L" end=" << end
                           << L" rva=0x" << std::hex << std::setw(8) << std::setfill(L'0') << rva
                           << L" length=0x" << length << std::dec << std::setfill(L' ')
                           << L" statement=";
                if (statement_result == S_OK) std::wcout << (statement ? 1 : 0);
                else std::wcout << L"?";
                std::wcout << L'\n';
                ++count;
            }
        }
    }
    std::wcout << L"TOTAL " << name << L": " << count << L" line records\n";
    if (count == 0) throw std::runtime_error("No line records for a requested source");
}
}

// Requires an installed DIA DLL, an existing image with matching PDB and requested source basenames; emits
// failures rather than inventing absent line coverage.
int wmain(int argc, wchar_t** argv) {
    if (argc < 4) {
        std::wcerr << L"Usage: EditorCoverageSymbols.exe <msdia140.dll> <image.dll> <source.cpp> ...\n";
        return 2;
    }
    try {
        ComScope com;
        Library dia(argv[1]);
        // Load the installed DIA server directly, without registry changes.
        using GetClass = HRESULT (STDAPICALLTYPE*)(REFCLSID, REFIID, LPVOID*);
        auto get_class = reinterpret_cast<GetClass>(GetProcAddress(dia.module, "DllGetClassObject"));
        if (!get_class) throw std::runtime_error("DIA DllGetClassObject not found");
        ComPtr<IClassFactory> factory;
        check(get_class(CLSID_DiaSource, __uuidof(IClassFactory),
                        reinterpret_cast<void**>(factory.GetAddressOf())), "DllGetClassObject");
        ComPtr<IDiaDataSource> source;
        check(factory->CreateInstance(nullptr, __uuidof(IDiaDataSource),
                                     reinterpret_cast<void**>(source.GetAddressOf())), "CreateInstance");
        // Match the PDB to the actual image using the image's debug directory.
        check(source->loadDataForExe(argv[2], nullptr, nullptr), "loadDataForExe");
        ComPtr<IDiaSession> session;
        check(source->openSession(session.GetAddressOf()), "openSession");
        std::wcout << L"IMAGE " << argv[2] << L'\n';
        for (int i = 3; i < argc; ++i) dump_file(session.Get(), argv[i]);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

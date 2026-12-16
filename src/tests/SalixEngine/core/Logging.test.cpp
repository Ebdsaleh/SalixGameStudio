// QA-006: Logging's LogMessage writes a time-stamped record to std::cerr; INFO/WARNING omit file/line while ERROR/DEBUG include them. The output uses local clock HH:MM:SS.mmm and the severity spellings INFO/WARN/ERROR/DEBUG.
// These tests redirect std::cerr to an owned stream and inspect record shape, payload bytes, source-location policy and log macro formatting; they do NOT validate any IDE file logger, asynchronous sink, persistence or exact wall-clock time.
// LOG_INFO/WARNING/ERROR/DEBUG build one ostringstream per call and must evaluate streamed expressions once. LOG_ASSERT(true, message) must evaluate condition once, skip message and produce no output; these tests do not intentionally trigger the failing assert/abort branch.
// =================================================================================
// Filename:    src/Tests/SalixEngine/core/Logging.test.cpp
// Description: Contains unit tests for the functions of the Logging class.
// ================================================================================= 

#include <doctest.h>
#include <Salix/core/Logging.h>
#include <iostream>
#include <sstream>
#include <string>

// This helper struct uses RAII (Resource Acquisition Is Initialization) to manage
// the redirection of std::cerr. When an object of this type is created, it
// redirects std::cerr. When it's destroyed (at the end of the scope), it
// automatically restores it.
struct CerrRedirect {
    CerrRedirect(std::stringstream& local_buffer) {
        // 1. Save the original buffer of std::cerr
        original_buffer = std::cerr.rdbuf();
        // 2. Redirect std::cerr to our local stringstream buffer
        std::cerr.rdbuf(local_buffer.rdbuf());
    }

    ~CerrRedirect() {
        // 3. Restore the original buffer when the object is destroyed
        std::cerr.rdbuf(original_buffer);
    }

private:
    std::streambuf* original_buffer;
};

TEST_SUITE("Salix::core::Logging") {
    // QA-006 teaching: Severity formatting — WARNING is intentionally displayed as WARN and does not append source-location text.
    TEST_CASE("LogMessage formats INFO and WARNING logs correctly") {
        // ARRANGE
        std::stringstream captured_output;
        // Redirect std::cerr to the stringstream.
        CerrRedirect CerrRedirect(captured_output);
        SUBCASE("for INFO") {
            // ARRANGE
            const std::string info_message = "This is an info-level message.";

            // ACT
            LOG_INFO(info_message);

            // ASSERT
            std::string log_string = captured_output.str();

            // Cannot check the exact timestamp, but can verify the key parts.
            CHECK(log_string.find("[INFO]") != std::string::npos);
            CHECK(log_string.find(info_message) != std::string::npos);
            // For INFO/WARN, the file and line number should not be present.
            CHECK(log_string.find(__FILE__) == std::string::npos);
        }
        SUBCASE("for WARN") {
            // ARRANGE
            const std::string warn_message = "Warning: This may cause issues.";

            // ACT
            LOG_WARNING(warn_message);

            // ASSERT
            std::string log_string = captured_output.str();

            CHECK(log_string.find("[WARN]") != std::string::npos);
            CHECK(log_string.find(warn_message) != std::string::npos);
            CHECK(log_string.find(__FILE__) == std::string::npos);
        }
    }
    // QA-006 teaching: Severity formatting — DEBUG/ERROR include [file:line] while preserving the original caller payload.
    TEST_CASE("LogMessage formats ERROR and DEBUG logs with file and line") {
        // This test covers the conditional branch in your LogMessage function. 
        // ARRANGE
        std::stringstream captured_output;
        CerrRedirect redirect(captured_output);
        SUBCASE("for ERROR") {
            // ARRANGE
            const std::string error_message = "An error occurred.";

            // ACT
            LOG_ERROR(error_message);

            // ASSERT
            std::string log_string = captured_output.str();
            
            CHECK(log_string.find("[ERROR]") != std::string::npos);
            CHECK(log_string.find(error_message) != std::string::npos);
            // For ERROR/DEBUG, the file and line number SHOULD be present.
            CHECK(log_string.find("Logging.test.cpp") != std::string::npos);
        }
        SUBCASE("for DEBUG") {
            // ARRANGE
            const std::string debug_message = "this is debug message.";

            // ACT
            LOG_DEBUG(debug_message);

            // ASSERT
            std::string log_string = captured_output.str();

            CHECK(log_string.find("[DEBUG]") != std::string::npos);
            CHECK(log_string.find(debug_message) != std::string::npos);
            CHECK(log_string.find("Logging.test.cpp") != std::string::npos);
        }
    }
}

// Diagnostic severity, source-location rules and macro evaluation contracts.
#include <algorithm>
TEST_SUITE("Salix::core::LoggingExtended") {
    // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
    TEST_CASE("logging info output includes message and excludes call-site filename") {
        std::stringstream output;
        CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "editor ready", "PrivateTest.cpp", 123);
        CHECK(output.str().find("[INFO] editor ready") != std::string::npos);
        CHECK(output.str().find("PrivateTest.cpp") == std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
    TEST_CASE("logging warning output uses WARN label and omits source location") {
        std::stringstream output;
        CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::WARNING, "cache is cold", "PrivateTest.cpp", 18);
        CHECK(output.str().find("[WARN] cache is cold") != std::string::npos);
        CHECK(output.str().find("PrivateTest.cpp") == std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("logging error output includes explicit filename and line number") {
        std::stringstream output;
        CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "scene failed", "SceneLoader.cpp", 47);
        CHECK(output.str().find("[ERROR] [SceneLoader.cpp:47] scene failed") != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("logging debug output includes supplied nested source path") {
        std::stringstream output;
        CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "heartbeat", "src/Salix/core/Engine.cpp", 225);
        CHECK(output.str().find("[DEBUG] [src/Salix/core/Engine.cpp:225] heartbeat") != std::string::npos);
    }

    // QA-006 teaching: Empty input branch — An empty message still emits timestamp, severity (and location when relevant), and exactly one trailing record newline.
    TEST_CASE("logging empty messages preserve level and location without crashing") {
        std::stringstream output;
        CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "", "Empty.cpp", 0);
        CHECK(output.str().find("[ERROR] [Empty.cpp:0] ") != std::string::npos);
        CHECK_FALSE(output.str().empty());
    }

    // QA-006 teaching: Record stream boundaries — Each direct LogMessage call ends with its own std::endl, so distinct payload/severity records retain call order rather than being concatenated or overwritten.
    TEST_CASE("logging each log call writes a separate completed newline") {
        std::stringstream output;
        CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "first");
        Salix::LogMessage(Salix::LogLevel::INFO, "second");
        const auto logs = output.str();
        CHECK(logs.find("first\n") != std::string::npos);
        CHECK(logs.find("second\n") != std::string::npos);
        CHECK(std::count(logs.begin(), logs.end(), '\n') == 2);
    }

    // QA-006 teaching: Stream-style logging macro — Width and numeric manipulators must apply to the local streamed value without changing severity or record boundaries.
    TEST_CASE("logging macro expression accepts stream manipulators and formatted numbers") {
        std::stringstream output;
        CerrRedirect redirect(output);
        LOG_INFO("value=" << std::hex << 255);
        CHECK(output.str().find("value=ff") != std::string::npos);
        CHECK(output.str().find("[INFO]") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — The macro wraps message in an ostringstream, so a side-effecting expression must be evaluated once, not once for formatting and again for emission.
    TEST_CASE("logging macro debug preserves filename and evaluates one expression once") {
        std::stringstream output;
        CerrRedirect redirect(output);
        int evaluations = 0;
        LOG_DEBUG("visit " << ++evaluations);
        CHECK(evaluations == 1);
        CHECK(output.str().find("visit 1") != std::string::npos);
        CHECK(output.str().find("Logging.test.cpp") != std::string::npos);
    }

    // QA-006 teaching: Satisfied assertion — LOG_ASSERT evaluates its condition once but must not evaluate the optional message expression or emit a record when the condition is true; the terminating failure path is not exercised.
    TEST_CASE("logging assert macro with true condition does not log or evaluate message") {
        std::stringstream output;
        CerrRedirect redirect(output);
        int message_evaluations = 0;
        LOG_ASSERT(true, (++message_evaluations, "not needed"));
        CHECK(message_evaluations == 0);
        CHECK(output.str().empty());
    }

    // QA-006 teaching: Record stream boundaries — Each direct LogMessage call ends with its own std::endl, so distinct payload/severity records retain call order rather than being concatenated or overwritten.
    TEST_CASE("logging log sequence preserves severity order and distinct payloads") {
        std::stringstream output;
        CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "init");
        Salix::LogMessage(Salix::LogLevel::WARNING, "warning");
        Salix::LogMessage(Salix::LogLevel::ERROR, "failure", "Engine.cpp", 66);
        const std::string data = output.str();
        const auto first = data.find("[INFO] init");
        const auto middle = data.find("[WARN] warning");
        const auto last = data.find("[ERROR] [Engine.cpp:66] failure");
        REQUIRE(first != std::string::npos);
        REQUIRE(middle != std::string::npos);
        REQUIRE(last != std::string::npos);
        CHECK(first < middle);
        CHECK(middle < last);
    }
}

// Additional diagnostic and deferred-delivery contracts.
#include <algorithm>
TEST_SUITE("Salix::core::LoggingBatch647") {
    // QA-006 teaching: Stream-style logging macro — The macro wraps message in an ostringstream, so a side-effecting expression must be evaluated once, not once for formatting and again for emission.
    TEST_CASE("INFO macro evaluates a stateful message expression exactly once") {
        std::stringstream captured;CerrRedirect redirect(captured);
        int evaluations=0;LOG_INFO("render pass "<<++evaluations);
        CHECK(evaluations==1);
        CHECK(captured.str().find("[INFO] render pass 1")!=std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — The macro wraps message in an ostringstream, so a side-effecting expression must be evaluated once, not once for formatting and again for emission.
    TEST_CASE("WARNING macro evaluates a stateful message expression exactly once") {
        std::stringstream captured;CerrRedirect redirect(captured);
        int evaluations=0;LOG_WARNING("retry "<<++evaluations);
        CHECK(evaluations==1);
        CHECK(captured.str().find("[WARN] retry 1")!=std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — The macro wraps message in an ostringstream, so a side-effecting expression must be evaluated once, not once for formatting and again for emission.
    TEST_CASE("ERROR macro evaluates a stateful message expression exactly once") {
        std::stringstream captured;CerrRedirect redirect(captured);
        int evaluations=0;LOG_ERROR("failure "<<++evaluations);
        CHECK(evaluations==1);
        CHECK(captured.str().find("[ERROR]")!=std::string::npos);
        CHECK(captured.str().find("failure 1")!=std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — The macro wraps message in an ostringstream, so a side-effecting expression must be evaluated once, not once for formatting and again for emission.
    TEST_CASE("DEBUG macro evaluates stateful expression only once") {
        std::stringstream captured;CerrRedirect redirect(captured);
        int evaluations=0;LOG_DEBUG("iteration "<<++evaluations);
        CHECK(evaluations==1);
        CHECK(captured.str().find("iteration 1")!=std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
    TEST_CASE("INFO log does not add source location even with a supplied line number") {
        std::stringstream captured;CerrRedirect redirect(captured);
        Salix::LogMessage(Salix::LogLevel::INFO,"ready","PrivateSource.cpp",99);
        const auto output=captured.str();
        CHECK(output.find("[INFO] ready")!=std::string::npos);
        CHECK(output.find("PrivateSource.cpp")==std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("DEBUG log preserves an explicit source filename and exact line number") {
        std::stringstream captured;CerrRedirect redirect(captured);
        Salix::LogMessage(Salix::LogLevel::DEBUG,"configured","Camera.cpp",314);
        CHECK(captured.str().find("[DEBUG] [Camera.cpp:314] configured")!=std::string::npos);
    }

    // QA-006 teaching: Record stream boundaries — Each direct LogMessage call ends with its own std::endl, so distinct payload/severity records retain call order rather than being concatenated or overwritten.
    TEST_CASE("logging two sequential events writes two distinct completed lines") {
        std::stringstream captured;CerrRedirect redirect(captured);
        Salix::LogMessage(Salix::LogLevel::INFO,"first");
        Salix::LogMessage(Salix::LogLevel::INFO,"second");
        const std::string output=captured.str();
        CHECK(std::count(output.begin(),output.end(),'\n')==2);
        CHECK(output.find("first\n")<output.find("second\n"));
    }

    // QA-006 teaching: Stream-style logging macro — Stream manipulators like std::hex belong to the single local ostringstream; formatted number text must reach the log payload unmodified.
    TEST_CASE("stream formatting from macro preserves hexadecimal and decimal independently") {
        std::stringstream captured;CerrRedirect redirect(captured);
        LOG_INFO("color="<<std::hex<<255);
        LOG_INFO("opacity="<<std::dec<<100);
        CHECK(captured.str().find("color=ff")!=std::string::npos);
        CHECK(captured.str().find("opacity=100")!=std::string::npos);
    }

    // QA-006 teaching: Satisfied assertion — LOG_ASSERT evaluates its condition once but must not evaluate the optional message expression or emit a record when the condition is true; the terminating failure path is not exercised.
    TEST_CASE("a satisfied logging assertion neither emits output nor evaluates its message") {
        std::stringstream captured;CerrRedirect redirect(captured);
        int evaluated=0;
        volatile int runtime_two=2;
        LOG_ASSERT(runtime_two+2==4,(++evaluated,"unreachable"));
        CHECK(evaluated==0);
        CHECK(captured.str().empty());
    }

    // QA-006 teaching: Opaque message payload — Preserve message bytes, including trailing spaces or punctuation, ahead of the logger's one final record terminator.
    TEST_CASE("a message containing punctuation retains its payload verbatim") {
        std::stringstream captured;CerrRedirect redirect(captured);
        const std::string payload="Realm=Demo; Camera:0, Player@(-3,4)!";
        Salix::LogMessage(Salix::LogLevel::WARNING,payload);
        CHECK(captured.str().find(payload)!=std::string::npos);
        CHECK(captured.str().find("[WARN]")!=std::string::npos);
    }
}

namespace {
class Batch1847CerrRedirect {
public:
    explicit Batch1847CerrRedirect(std::stringstream& buffer)
        : original(std::cerr.rdbuf(buffer.rdbuf())) {}
    ~Batch1847CerrRedirect() { std::cerr.rdbuf(original); }
private:
    std::streambuf* original;
};
}

TEST_SUITE("Salix::core::LoggingBatch1847") {
    // QA-006 teaching: Unknown LogLevel fallback — The switch has no matching label for an invalid enumerator; emit an empty severity slot and the original payload without pretending this was ERROR/DEBUG or appending source location.
    TEST_CASE("unknown log level keeps an empty severity label without crashing") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(static_cast<Salix::LogLevel>(999), "mystery", "Unknown.cpp", 12);
        CHECK(output.str().find("[] mystery") != std::string::npos);
    }

    // QA-006 teaching: Unknown LogLevel fallback — The switch has no matching label for an invalid enumerator; emit an empty severity slot and the original payload without pretending this was ERROR/DEBUG or appending source location.
    TEST_CASE("unknown log level does not opt into error source-location formatting") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(static_cast<Salix::LogLevel>(-1), "mystery", "ShouldNotAppear.cpp", 44);
        CHECK(output.str().find("ShouldNotAppear.cpp") == std::string::npos);
        CHECK(output.str().find("mystery") != std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Newlines already inside the payload must survive byte-for-byte; the logger appends its own final record newline in addition.
    TEST_CASE("warning preserves embedded newline payloads verbatim") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::WARNING, "first line\nsecond line", "Ignored.cpp", 3);
        CHECK(output.str().find("first line\nsecond line") != std::string::npos);
        const auto text = output.str();
        CHECK(std::count(text.begin(), text.end(), '\n') >= 2);
    }

    // QA-006 teaching: Call-site location policy — The diagnostic line number is formatted as the caller supplied it, even if zero, negative or very large; logger is not a source parser.
    TEST_CASE("debug formatting preserves a negative diagnostic line number") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "probe", "Debug.cpp", -7);
        CHECK(output.str().find("[DEBUG] [Debug.cpp:-7] probe") != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("error formatting preserves source paths containing spaces") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "failed", "C:/My Project/Scene.cpp", 81);
        CHECK(output.str().find("[C:/My Project/Scene.cpp:81]") != std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Payload characters that resemble severity fields or formatting syntax remain literal data and must not be reparsed.
    TEST_CASE("info payload containing bracket tokens is not reinterpreted") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        const std::string payload = "[user] [DEBUG] literal";
        Salix::LogMessage(Salix::LogLevel::INFO, payload, "Ignored.cpp", 1);
        CHECK(output.str().find(payload) != std::string::npos);
        CHECK(output.str().find("Ignored.cpp") == std::string::npos);
    }

    // QA-006 teaching: Empty input branch — An empty message still emits timestamp, severity (and location when relevant), and exactly one trailing record newline.
    TEST_CASE("empty warning still emits a complete severity line") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::WARNING, "", "Ignored.cpp", 0);
        CHECK(output.str().find("[WARN] \n") != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("direct debug calls keep one newline per completed record") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "one", "D.cpp", 1);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "two", "D.cpp", 2);
        const auto text = output.str();
        CHECK(std::count(text.begin(), text.end(), '\n') == 2);
        CHECK(text.find("one") < text.find("two"));
    }

    // QA-006 teaching: Stream-style logging macro — DEBUG/ERROR macros capture __FILE__ and __LINE__ for the source prefix without evaluating the message twice.
    TEST_CASE("macro and direct debug calls share the same severity spelling") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        LOG_DEBUG("macro");
        Salix::LogMessage(Salix::LogLevel::DEBUG, "direct", "Direct.cpp", 9);
        const auto text = output.str();
        const auto first = text.find("[DEBUG]");
        REQUIRE(first != std::string::npos);
        CHECK(text.find("[DEBUG]", first + 1) != std::string::npos);
    }

    // QA-006 teaching: Timestamp shape — Only separator and digit placement of HH:MM:SS.mmm is asserted; this cannot prove the exact current time or any ordering between processes.
    TEST_CASE("timestamp prefix keeps HH MM SS and millisecond separators") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "shape", "Ignored.cpp", 0);
        const auto text = output.str();
        REQUIRE(text.size() > 14);
        CHECK(text[0] == '[');
        CHECK(text[3] == ':');
        CHECK(text[6] == ':');
        CHECK(text[9] == '.');
        CHECK(text[13] == ']');
    }
}

TEST_SUITE("Salix::core::LoggingBatch2547") {
    // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
    TEST_CASE("batch2547 info log emits INFO severity and omits source location") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO,"info2547","Info.cpp",2547);
        CHECK(output.str().find("[INFO] info2547")!=std::string::npos); CHECK(output.str().find("Info.cpp")==std::string::npos);
    }
    // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
    TEST_CASE("batch2547 warning log emits WARN severity and omits source location") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::WARNING,"warn2547","Warning.cpp",2547);
        CHECK(output.str().find("[WARN] warn2547")!=std::string::npos); CHECK(output.str().find("Warning.cpp")==std::string::npos);
    }
    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("batch2547 error log emits ERROR severity with exact source location") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR,"error2547","Error2547.cpp",77);
        CHECK(output.str().find("[ERROR] [Error2547.cpp:77] error2547")!=std::string::npos);
    }
    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("batch2547 debug log emits DEBUG severity with exact source location") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG,"debug2547","Debug2547.cpp",88);
        CHECK(output.str().find("[DEBUG] [Debug2547.cpp:88] debug2547")!=std::string::npos);
    }
    // QA-006 teaching: Empty input branch — An empty message still emits timestamp, severity (and location when relevant), and exactly one trailing record newline.
    TEST_CASE("batch2547 empty info payload still emits one completed record") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO,"","Ignored.cpp",1);
        const auto text=output.str(); CHECK(text.find("[INFO] ")!=std::string::npos); CHECK(std::count(text.begin(),text.end(),'\n')==1);
    }
    // QA-006 teaching: Opaque message payload — Newlines already inside the payload must survive byte-for-byte; the logger appends its own final record newline in addition.
    TEST_CASE("batch2547 multiline error payload preserves source prefix and payload lines") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR,"line1\nline2","Multi.cpp",12);
        const auto text=output.str(); CHECK(text.find("[Multi.cpp:12] line1\nline2")!=std::string::npos); CHECK(std::count(text.begin(),text.end(),'\n')==2);
    }
    // QA-006 teaching: Empty input branch — ERROR/DEBUG still format the location delimiters when filename is an empty C-string; empty metadata is not a reason to omit the field.
    TEST_CASE("batch2547 source filename may be empty for debug record") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG,"empty-source","",0);
        CHECK(output.str().find("[DEBUG] [:0] empty-source")!=std::string::npos);
    }
    // QA-006 teaching: Call-site location policy — The diagnostic line number is formatted as the caller supplied it, even if zero, negative or very large; logger is not a source parser.
    TEST_CASE("batch2547 very large line number is preserved textually") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR,"large-line","Huge.cpp",2147483647);
        CHECK(output.str().find("[Huge.cpp:2147483647] large-line")!=std::string::npos);
    }
    // QA-006 teaching: Opaque message payload — Payload characters that resemble severity fields or formatting syntax remain literal data and must not be reparsed.
    TEST_CASE("batch2547 payload with percent tokens is not treated as a format string") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        const std::string payload="%s %d %% {2547}"; Salix::LogMessage(Salix::LogLevel::INFO,payload);
        CHECK(output.str().find(payload)!=std::string::npos);
    }
    // QA-006 teaching: Record stream boundaries — Each direct LogMessage call ends with its own std::endl, so distinct payload/severity records retain call order rather than being concatenated or overwritten.
    TEST_CASE("batch2547 sequential mixed severity records retain independent formatting") {
        std::stringstream output; Batch1847CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO,"first","A.cpp",1); Salix::LogMessage(Salix::LogLevel::ERROR,"second","B.cpp",2);
        const auto text=output.str(); CHECK(text.find("[INFO] first")!=std::string::npos); CHECK(text.find("[ERROR] [B.cpp:2] second")!=std::string::npos);
        CHECK(text.find("A.cpp")==std::string::npos); CHECK(std::count(text.begin(),text.end(),'\n')==2);
    }
}

TEST_SUITE("Salix::core::LoggingBatch3247") {
 // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
 TEST_CASE("batch3247 direct info ignores supplied source location") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(Salix::LogLevel::INFO,"info3247","source3247.cpp",3247); CHECK(o.str().find("[INFO] info3247")!=std::string::npos); CHECK(o.str().find("source3247.cpp")==std::string::npos); }
 // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
 TEST_CASE("batch3247 direct warning ignores supplied source location") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(Salix::LogLevel::WARNING,"warn3247","source3247.cpp",3247); CHECK(o.str().find("[WARN] warn3247")!=std::string::npos); CHECK(o.str().find("source3247.cpp")==std::string::npos); }
 // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
 TEST_CASE("batch3247 direct error preserves exact positive source line") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(Salix::LogLevel::ERROR,"error3247","error source.cpp",3247); CHECK(o.str().find("[ERROR]")!=std::string::npos); CHECK(o.str().find("[error source.cpp:3247]")!=std::string::npos); }
 // QA-006 teaching: Call-site location policy — The diagnostic line number is formatted as the caller supplied it, even if zero, negative or very large; logger is not a source parser.
 TEST_CASE("batch3247 direct debug preserves zero source line") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(Salix::LogLevel::DEBUG,"debug3247","debug.cpp",0); CHECK(o.str().find("[debug.cpp:0]")!=std::string::npos); }
 // QA-006 teaching: Unknown LogLevel fallback — The switch has no matching label for an invalid enumerator; emit an empty severity slot and the original payload without pretending this was ERROR/DEBUG or appending source location.
 TEST_CASE("batch3247 unknown severity stays blank and omits source location") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(static_cast<Salix::LogLevel>(999),"unknown3247","hidden.cpp",9); CHECK(o.str().find("[] unknown3247")!=std::string::npos); CHECK(o.str().find("hidden.cpp")==std::string::npos); }
 // QA-006 teaching: Opaque message payload — Control characters in the original message are data; logging adds a record boundary but does not sanitize the payload.
 TEST_CASE("batch3247 tab characters in payload are preserved verbatim") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(Salix::LogLevel::INFO,"a\tb\tc","x",1); CHECK(o.str().find("a\tb\tc")!=std::string::npos); }
 // QA-006 teaching: Opaque message payload — Control characters in the original message are data; logging adds a record boundary but does not sanitize the payload.
 TEST_CASE("batch3247 empty filename remains representable for error location") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(Salix::LogLevel::ERROR,"empty-file","",17); CHECK(o.str().find("[:17]")!=std::string::npos); }
 // QA-006 teaching: Call-site location policy — The diagnostic line number is formatted as the caller supplied it, even if zero, negative or very large; logger is not a source parser.
 TEST_CASE("batch3247 negative debug line remains textual diagnostic value") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(Salix::LogLevel::DEBUG,"negative-line","diag.cpp",-3247); CHECK(o.str().find("[diag.cpp:-3247]")!=std::string::npos); }
 // QA-006 teaching: Opaque message payload — Payload characters that resemble severity fields or formatting syntax remain literal data and must not be reparsed.
 TEST_CASE("batch3247 payload bracket text is never parsed as severity") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(Salix::LogLevel::WARNING,"[ERROR] payload3247","x",1); CHECK(o.str().find("[WARN] [ERROR] payload3247")!=std::string::npos); }
 // QA-006 teaching: Record stream boundaries — Each direct LogMessage call ends with its own std::endl, so distinct payload/severity records retain call order rather than being concatenated or overwritten.
 TEST_CASE("batch3247 two direct records each terminate with one newline") { std::stringstream o; CerrRedirect r(o); Salix::LogMessage(Salix::LogLevel::INFO,"first3247","x",1); Salix::LogMessage(Salix::LogLevel::DEBUG,"second3247","y",2); const std::string text=o.str(); CHECK(std::count(text.begin(),text.end(),'\n')==2); }
}
TEST_SUITE("Salix::core::LoggingBatch3647") {
    // QA-006 teaching: Opaque message payload — UTF-8 message bytes must be preserved through std::cerr as supplied, without transcoding or trimming.
    TEST_CASE("batch3647 info preserves UTF8 payload bytes without source location") {
        std::stringstream output; CerrRedirect redirect(output);
        const std::string payload = u8"café-控制-3647";
        Salix::LogMessage(Salix::LogLevel::INFO, payload, "hidden.cpp", 3647);
        CHECK(output.str().find(payload) != std::string::npos);
        CHECK(output.str().find("hidden.cpp") == std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Control characters in the original message are data; logging adds a record boundary but does not sanitize the payload.
    TEST_CASE("batch3647 warning preserves carriage return and tab payload characters") {
        std::stringstream output; CerrRedirect redirect(output);
        const std::string payload = "first\rsecond\tthird";
        Salix::LogMessage(Salix::LogLevel::WARNING, payload, "ignored.cpp", 1);
        CHECK(output.str().find("[WARN] " + payload) != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("batch3647 error preserves path-like source name exactly") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "path-source", "src/core/Logging.cpp", 3647);
        CHECK(output.str().find("[src/core/Logging.cpp:3647] path-source") != std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Newlines already inside the payload must survive byte-for-byte; the logger appends its own final record newline in addition.
    TEST_CASE("batch3647 debug multiline payload adds only payload and record newlines") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "one\ntwo\nthree", "Debug3647.cpp", 7);
        const auto text = output.str();
        CHECK(text.find("[DEBUG] [Debug3647.cpp:7] one\ntwo\nthree") != std::string::npos);
        CHECK(std::count(text.begin(), text.end(), '\n') == 3);
    }

    // QA-006 teaching: Unknown LogLevel fallback — The switch has no matching label for an invalid enumerator; emit an empty severity slot and the original payload without pretending this was ERROR/DEBUG or appending source location.
    TEST_CASE("batch3647 unknown negative severity keeps blank severity token") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(static_cast<Salix::LogLevel>(-1), "unknown-negative3647", "ignored.cpp", 5);
        CHECK(output.str().find("[] unknown-negative3647") != std::string::npos);
        CHECK(output.str().find("ignored.cpp") == std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — Width and numeric manipulators must apply to the local streamed value without changing severity or record boundaries.
    TEST_CASE("batch3647 info macro formats streamed expression content") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_INFO("value=" << 3647 << ", ok=" << true);
        CHECK(output.str().find("[INFO] value=3647, ok=1") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — Width and numeric manipulators must apply to the local streamed value without changing severity or record boundaries.
    TEST_CASE("batch3647 warning macro formats streamed floating value") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_WARNING("ratio=" << 3.5);
        CHECK(output.str().find("[WARN] ratio=3.5") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — DEBUG/ERROR macros capture __FILE__ and __LINE__ for the source prefix without evaluating the message twice.
    TEST_CASE("batch3647 error macro includes source location and payload") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_ERROR("macro-error-3647");
        const auto text = output.str();
        CHECK(text.find("[ERROR] [") != std::string::npos);
        CHECK(text.find("macro-error-3647") != std::string::npos);
        CHECK(text.find(":") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — DEBUG/ERROR macros capture __FILE__ and __LINE__ for the source prefix without evaluating the message twice.
    TEST_CASE("batch3647 debug macro includes source location and payload") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_DEBUG("macro-debug-3647");
        const auto text = output.str();
        CHECK(text.find("[DEBUG] [") != std::string::npos);
        CHECK(text.find("macro-debug-3647") != std::string::npos);
    }

    // QA-006 teaching: Satisfied assertion — LOG_ASSERT evaluates its condition once but must not evaluate the optional message expression or emit a record when the condition is true; the terminating failure path is not exercised.
    TEST_CASE("batch3647 successful log assertion emits no record") {
        std::stringstream output; CerrRedirect redirect(output);
        volatile int runtime_value = 3647;
        LOG_ASSERT(runtime_value == 3647, "should not fire");
        CHECK(output.str().empty());
    }
}

TEST_SUITE("Salix::core::LoggingBatch4047") {
    // QA-006 teaching: Empty input branch — An empty message still emits timestamp, severity (and location when relevant), and exactly one trailing record newline.
    TEST_CASE("batch4047 empty info payload still emits severity and record terminator") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "", "ignored.cpp", 1);
        CHECK(output.str().find("[INFO] ") != std::string::npos);
        CHECK(output.str().find("ignored.cpp") == std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Control characters in the original message are data; logging adds a record boundary but does not sanitize the payload.
    TEST_CASE("batch4047 empty error source name remains representable") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "failure4047", "", 0);
        CHECK(output.str().find("[ERROR] [:0] failure4047") != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("batch4047 debug preserves Windows style source path verbatim") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "debug4047", "C:\\src\\Salix\\Probe.cpp", 4047);
        CHECK(output.str().find("[C:\\src\\Salix\\Probe.cpp:4047] debug4047") != std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Payload characters that resemble severity fields or formatting syntax remain literal data and must not be reparsed.
    TEST_CASE("batch4047 warning payload with bracket tokens remains literal") {
        std::stringstream output; CerrRedirect redirect(output);
        const std::string payload = "[ERROR] [literal] warning4047";
        Salix::LogMessage(Salix::LogLevel::WARNING, payload, "ignored.cpp", 2);
        CHECK(output.str().find("[WARN] " + payload) != std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Control characters in the original message are data; logging adds a record boundary but does not sanitize the payload.
    TEST_CASE("batch4047 info preserves carriage return and tab characters") {
        std::stringstream output; CerrRedirect redirect(output);
        const std::string payload = "left\tright\rnext";
        Salix::LogMessage(Salix::LogLevel::INFO, payload, "ignored.cpp", 3);
        CHECK(output.str().find(payload) != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — The diagnostic line number is formatted as the caller supplied it, even if zero, negative or very large; logger is not a source parser.
    TEST_CASE("batch4047 negative error line is emitted textually") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "negative-line", "Probe.cpp", -4047);
        CHECK(output.str().find("[Probe.cpp:-4047] negative-line") != std::string::npos);
    }

    // QA-006 teaching: Unknown LogLevel fallback — The switch has no matching label for an invalid enumerator; emit an empty severity slot and the original payload without pretending this was ERROR/DEBUG or appending source location.
    TEST_CASE("batch4047 unknown positive severity retains blank level token") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(static_cast<Salix::LogLevel>(4047), "unknown4047", "hidden.cpp", 4);
        CHECK(output.str().find("[] unknown4047") != std::string::npos);
        CHECK(output.str().find("hidden.cpp") == std::string::npos);
    }

    // QA-006 teaching: Record stream boundaries — Each direct LogMessage call ends with its own std::endl, so distinct payload/severity records retain call order rather than being concatenated or overwritten.
    TEST_CASE("batch4047 sequential info and warning records preserve call order") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "first4047", "a.cpp", 1);
        Salix::LogMessage(Salix::LogLevel::WARNING, "second4047", "b.cpp", 2);
        const auto text = output.str();
        REQUIRE(text.find("first4047") != std::string::npos);
        REQUIRE(text.find("second4047") != std::string::npos);
        CHECK(text.find("first4047") < text.find("second4047"));
    }

    // QA-006 teaching: Stream-style logging macro — INFO/WARN macro formats payload text via ostringstream but the LogMessage record must omit location metadata for these levels.
    TEST_CASE("batch4047 info macro streams mixed text and integer payload") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_INFO("batch=" << 4047 << ", state=green");
        CHECK(output.str().find("[INFO] batch=4047, state=green") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — DEBUG/ERROR macros capture __FILE__ and __LINE__ for the source prefix without evaluating the message twice.
    TEST_CASE("batch4047 warning macro omits source location while retaining payload") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_WARNING("warning-macro-4047");
        const auto text = output.str();
        CHECK(text.find("[WARN] warning-macro-4047") != std::string::npos);
        CHECK(text.find(__FILE__) == std::string::npos);
    }
}

TEST_SUITE("Salix::core::LoggingBatch4347") {
    // QA-006 teaching: Opaque message payload — UTF-8 message bytes must be preserved through std::cerr as supplied, without transcoding or trimming.
    TEST_CASE("batch4347 info record preserves UTF8 payload bytes") {
        std::stringstream output; CerrRedirect redirect(output);
        const std::string payload = u8"héllo_控制_4347";
        Salix::LogMessage(Salix::LogLevel::INFO, payload, "ignored.cpp", 1);
        CHECK(output.str().find(payload) != std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Preserve message bytes, including trailing spaces or punctuation, ahead of the logger's one final record terminator.
    TEST_CASE("batch4347 warning record preserves trailing spaces before newline") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::WARNING, "payload4347   ", "ignored.cpp", 2);
        CHECK(output.str().find("[WARN] payload4347   \n") != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("batch4347 error source filename containing spaces is emitted verbatim") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "error4347", "Folder Name/File 4347.cpp", 4347);
        CHECK(output.str().find("[Folder Name/File 4347.cpp:4347] error4347") != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — The diagnostic line number is formatted as the caller supplied it, even if zero, negative or very large; logger is not a source parser.
    TEST_CASE("batch4347 debug source accepts negative diagnostic line number") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "debug4347", "Diag.cpp", -47);
        CHECK(output.str().find("[Diag.cpp:-47] debug4347") != std::string::npos);
    }

    // QA-006 teaching: Unknown LogLevel fallback — The switch has no matching label for an invalid enumerator; emit an empty severity slot and the original payload without pretending this was ERROR/DEBUG or appending source location.
    TEST_CASE("batch4347 unknown negative severity emits blank severity label without source") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(static_cast<Salix::LogLevel>(-1), "unknown4347", "Hidden.cpp", 99);
        CHECK(output.str().find("[] unknown4347") != std::string::npos);
        CHECK(output.str().find("Hidden.cpp") == std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — std::string's byte length and ostringstream insertion preserve embedded NUL payload bytes rather than relying on strlen.
    TEST_CASE("batch4347 embedded null bytes in payload are preserved by stream insertion") {
        std::stringstream output; CerrRedirect redirect(output);
        const std::string payload("A\0B4347", 7);
        Salix::LogMessage(Salix::LogLevel::INFO, payload, "ignored.cpp", 1);
        const auto text = output.str();
        CHECK(text.find(payload) != std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Control characters in the original message are data; logging adds a record boundary but does not sanitize the payload.
    TEST_CASE("batch4347 carriage return in payload is preserved verbatim") {
        std::stringstream output; CerrRedirect redirect(output);
        const std::string payload = "left\rright4347";
        Salix::LogMessage(Salix::LogLevel::INFO, payload, "ignored.cpp", 1);
        CHECK(output.str().find(payload) != std::string::npos);
    }

    // QA-006 teaching: Record stream boundaries — Each direct LogMessage call ends with its own std::endl, so distinct payload/severity records retain call order rather than being concatenated or overwritten.
    TEST_CASE("batch4347 sequential records preserve call order across severities") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "first4347", "A.cpp", 1);
        Salix::LogMessage(Salix::LogLevel::INFO, "second4347", "B.cpp", 2);
        Salix::LogMessage(Salix::LogLevel::ERROR, "third4347", "C.cpp", 3);
        const auto text = output.str();
        const auto a = text.find("first4347");
        const auto b = text.find("second4347");
        const auto c = text.find("third4347");
        REQUIRE(a != std::string::npos); REQUIRE(b != std::string::npos); REQUIRE(c != std::string::npos);
        CHECK(a < b); CHECK(b < c);
    }

    // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
    TEST_CASE("batch4347 info and warning never expose supplied line numbers") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "info4347", "Info4347.cpp", 111111);
        Salix::LogMessage(Salix::LogLevel::WARNING, "warn4347", "Warn4347.cpp", 222222);
        const auto text = output.str();
        CHECK(text.find("Info4347.cpp") == std::string::npos);
        CHECK(text.find("Warn4347.cpp") == std::string::npos);
        CHECK(text.find("111111") == std::string::npos);
        CHECK(text.find("222222") == std::string::npos);
    }

    // QA-006 teaching: Empty input branch — ERROR/DEBUG still format the location delimiters when filename is an empty C-string; empty metadata is not a reason to omit the field.
    TEST_CASE("batch4347 empty debug payload still includes source and completes one record") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "", "Empty4347.cpp", 7);
        const auto text = output.str();
        CHECK(text.find("[DEBUG] [Empty4347.cpp:7] ") != std::string::npos);
        CHECK(!text.empty());
        CHECK(text.back() == '\n');
    }
}

TEST_SUITE("Salix::core::LoggingBatch4847") {
    // QA-006 teaching: Empty input branch — ERROR/DEBUG still format the location delimiters when filename is an empty C-string; empty metadata is not a reason to omit the field.
    TEST_CASE("batch4847 error with empty source name preserves explicit colon and zero line") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "empty-source-4847", "", 0);
        CHECK(output.str().find("[ERROR] [:0] empty-source-4847") != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("batch4847 debug source path containing colon is preserved verbatim") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "drive4847", "C:\\Batch4847\\Probe.cpp", 48);
        CHECK(output.str().find("[DEBUG] [C:\\Batch4847\\Probe.cpp:48] drive4847") != std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Payload characters that resemble severity fields or formatting syntax remain literal data and must not be reparsed.
    TEST_CASE("batch4847 message containing only bracket tokens is preserved verbatim") {
        std::stringstream output; CerrRedirect redirect(output);
        const std::string payload = "[][][4847]";
        Salix::LogMessage(Salix::LogLevel::INFO, payload, "ignored.cpp", 1);
        CHECK(output.str().find("[INFO] " + payload) != std::string::npos);
    }

    // QA-006 teaching: Unknown LogLevel fallback — The switch has no matching label for an invalid enumerator; emit an empty severity slot and the original payload without pretending this was ERROR/DEBUG or appending source location.
    TEST_CASE("batch4847 unknown severity still emits payload and exactly one completed line") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(static_cast<Salix::LogLevel>(4847), "unknown4847", "hidden.cpp", 4847);
        const auto text = output.str();
        CHECK(text.find("[] unknown4847") != std::string::npos);
        CHECK_FALSE(text.empty());
        CHECK(text.back() == '\n');
        CHECK(text.find("hidden.cpp") == std::string::npos);
    }

    // QA-006 teaching: Record stream boundaries — Each direct LogMessage call ends with its own std::endl, so distinct payload/severity records retain call order rather than being concatenated or overwritten.
    TEST_CASE("batch4847 two direct records each terminate independently") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "first4847", "", 0);
        Salix::LogMessage(Salix::LogLevel::INFO, "second4847", "", 0);
        const auto text = output.str();
        const auto first_end = text.find('\n');
        REQUIRE(first_end != std::string::npos);
        CHECK(text.find('\n', first_end + 1) != std::string::npos);
        CHECK(text.find("first4847") < text.find("second4847"));
    }

    // QA-006 teaching: Stream-style logging macro — Width and numeric manipulators must apply to the local streamed value without changing severity or record boundaries.
    TEST_CASE("batch4847 info macro streams boolean and integer values using default stream formatting") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_INFO("flag=" << true << ", count=" << 4847);
        CHECK(output.str().find("[INFO] flag=1, count=4847") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — The macro wraps message in an ostringstream, so a side-effecting expression must be evaluated once, not once for formatting and again for emission.
    TEST_CASE("batch4847 warning macro streams temporary string expression exactly once") {
        std::stringstream output; CerrRedirect redirect(output);
        int evaluations = 0;
        auto make_payload = [&]() { ++evaluations; return std::string("temporary4847"); };
        LOG_WARNING(make_payload());
        CHECK(evaluations == 1);
        CHECK(output.str().find("[WARN] temporary4847") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — Stream manipulators like std::hex belong to the single local ostringstream; formatted number text must reach the log payload unmodified.
    TEST_CASE("batch4847 error macro retains hexadecimal stream formatting in payload") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_ERROR("hex=" << std::hex << 0x4847);
        CHECK(output.str().find("hex=4847") != std::string::npos);
        CHECK(output.str().find(__FILE__) != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — DEBUG/ERROR macros capture __FILE__ and __LINE__ for the source prefix without evaluating the message twice.
    TEST_CASE("batch4847 debug macro preserves embedded tab in streamed payload") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_DEBUG("left\t" << "right4847");
        CHECK(output.str().find("left\tright4847") != std::string::npos);
        CHECK(output.str().find("[DEBUG]") != std::string::npos);
    }

    // QA-006 teaching: Satisfied assertion — LOG_ASSERT evaluates its condition once but must not evaluate the optional message expression or emit a record when the condition is true; the terminating failure path is not exercised.
    TEST_CASE("batch4847 satisfied assert leaves redirected output untouched and message unevaluated") {
        std::stringstream output; CerrRedirect redirect(output);
        int evaluations = 0;
        LOG_ASSERT(true, (++evaluations, "should-not-run-4847"));
        CHECK(evaluations == 0);
        CHECK(output.str().empty());
    }
}

TEST_SUITE("Salix::core::LoggingBatch5047") {
    // QA-006 teaching: Empty input branch — ERROR/DEBUG still format the location delimiters when filename is an empty C-string; empty metadata is not a reason to omit the field.
    TEST_CASE("batch5047 info ignores empty source metadata and preserves payload") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "info5047", "", -7);
        const auto text = output.str();
        CHECK(text.find("[INFO] info5047") != std::string::npos);
        CHECK(text.find(":-7") == std::string::npos);
    }

    // QA-006 teaching: Opaque message payload — Newlines already inside the payload must survive byte-for-byte; the logger appends its own final record newline in addition.
    TEST_CASE("batch5047 warning preserves embedded newline payload bytes") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::WARNING, "line1\nline2-5047", "ignored.cpp", 5);
        const auto text = output.str();
        CHECK(text.find("[WARN] line1\nline2-5047") != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — The diagnostic line number is formatted as the caller supplied it, even if zero, negative or very large; logger is not a source parser.
    TEST_CASE("batch5047 error preserves negative diagnostic line number") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "error5047", "Negative.cpp", -5047);
        CHECK(output.str().find("[ERROR] [Negative.cpp:-5047] error5047") != std::string::npos);
    }

    // QA-006 teaching: Empty input branch — ERROR/DEBUG still format the location delimiters when filename is an empty C-string; empty metadata is not a reason to omit the field.
    TEST_CASE("batch5047 debug with empty filename still emits explicit source location") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "debug5047", "", 47);
        CHECK(output.str().find("[DEBUG] [:47] debug5047") != std::string::npos);
    }

    // QA-006 teaching: Unknown LogLevel fallback — The switch has no matching label for an invalid enumerator; emit an empty severity slot and the original payload without pretending this was ERROR/DEBUG or appending source location.
    TEST_CASE("batch5047 unknown negative severity omits source location but keeps payload") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(static_cast<Salix::LogLevel>(-5047), "unknown-negative", "Hidden.cpp", 9);
        const auto text = output.str();
        CHECK(text.find("[] unknown-negative") != std::string::npos);
        CHECK(text.find("Hidden.cpp") == std::string::npos);
    }

    // QA-006 teaching: Record stream boundaries — Each direct LogMessage call ends with its own std::endl, so distinct payload/severity records retain call order rather than being concatenated or overwritten.
    TEST_CASE("batch5047 mixed severity records preserve emission order") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "first5047");
        Salix::LogMessage(Salix::LogLevel::WARNING, "second5047");
        Salix::LogMessage(Salix::LogLevel::DEBUG, "third5047", "Order.cpp", 3);
        const auto text = output.str();
        CHECK(text.find("first5047") < text.find("second5047"));
        CHECK(text.find("second5047") < text.find("third5047"));
    }

    // QA-006 teaching: Stream-style logging macro — The temporary ostringstream respects boolalpha and combines payload with the automatically captured call-site source when severity requires it.
    TEST_CASE("batch5047 info macro honors boolalpha stream manipulator") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_INFO(std::boolalpha << true << "-5047");
        CHECK(output.str().find("[INFO] true-5047") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — Width and numeric manipulators must apply to the local streamed value without changing severity or record boundaries.
    TEST_CASE("batch5047 warning macro honors width formatting in streamed payload") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_WARNING("n=" << std::setw(4) << 7);
        CHECK(output.str().find("[WARN] n=   7") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — DEBUG/ERROR macros capture __FILE__ and __LINE__ for the source prefix without evaluating the message twice.
    TEST_CASE("batch5047 error macro emits payload and captured call site") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_ERROR("macro-error-5047");
        const auto text = output.str();
        CHECK(text.find("macro-error-5047") != std::string::npos);
        CHECK(text.find(__FILE__) != std::string::npos);
        CHECK(text.find("[ERROR]") != std::string::npos);
    }

    // QA-006 teaching: Satisfied assertion — LOG_ASSERT evaluates its condition once but must not evaluate the optional message expression or emit a record when the condition is true; the terminating failure path is not exercised.
    TEST_CASE("batch5047 satisfied assert evaluates condition once and never evaluates message") {
        std::stringstream output; CerrRedirect redirect(output);
        int condition_calls = 0;
        int message_calls = 0;
        LOG_ASSERT((++condition_calls) == 1, (++message_calls, "unused5047"));
        CHECK(condition_calls == 1);
        CHECK(message_calls == 0);
        CHECK(output.str().empty());
    }
}

TEST_SUITE("Salix::core::LoggingBatch5447") {
    // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
    TEST_CASE("batch5447 info omits supplied source metadata") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "info5447", "Hidden5447.cpp", 54);
        const auto text = output.str();
        CHECK(text.find("[INFO] info5447") != std::string::npos);
        CHECK(text.find("Hidden5447.cpp") == std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — INFO and WARN ignore supplied file/line arguments; source metadata is reserved for ERROR and DEBUG only.
    TEST_CASE("batch5447 warning omits supplied source metadata") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::WARNING, "warn5447", "HiddenWarn.cpp", 47);
        const auto text = output.str();
        CHECK(text.find("[WARN] warn5447") != std::string::npos);
        CHECK(text.find("HiddenWarn.cpp") == std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — ERROR/DEBUG include the source path and exact numeric line in [file:line]; paths, spaces and punctuation must not be normalized.
    TEST_CASE("batch5447 error includes exact supplied source metadata") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::ERROR, "error5447", "Error5447.cpp", 5447);
        CHECK(output.str().find("[ERROR] [Error5447.cpp:5447] error5447") != std::string::npos);
    }

    // QA-006 teaching: Call-site location policy — The diagnostic line number is formatted as the caller supplied it, even if zero, negative or very large; logger is not a source parser.
    TEST_CASE("batch5447 debug includes zero line source metadata") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::DEBUG, "debug5447", "Debug5447.cpp", 0);
        CHECK(output.str().find("[DEBUG] [Debug5447.cpp:0] debug5447") != std::string::npos);
    }

    // QA-006 teaching: Unknown LogLevel fallback — The switch has no matching label for an invalid enumerator; emit an empty severity slot and the original payload without pretending this was ERROR/DEBUG or appending source location.
    TEST_CASE("batch5447 unknown positive severity emits empty level and no source") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(static_cast<Salix::LogLevel>(5447), "unknown5447", "Hidden.cpp", 1);
        const auto text = output.str();
        CHECK(text.find("[] unknown5447") != std::string::npos);
        CHECK(text.find("Hidden.cpp") == std::string::npos);
    }

    // QA-006 teaching: Empty input branch — An empty message still emits timestamp, severity (and location when relevant), and exactly one trailing record newline.
    TEST_CASE("batch5447 empty payload still emits selected level and newline") {
        std::stringstream output; CerrRedirect redirect(output);
        Salix::LogMessage(Salix::LogLevel::INFO, "");
        const auto text = output.str();
        CHECK(text.find("[INFO] ") != std::string::npos);
        REQUIRE_FALSE(text.empty());
        CHECK(text.back() == '\n');
    }

    // QA-006 teaching: Stream-style logging macro — The macro wraps message in an ostringstream, so a side-effecting expression must be evaluated once, not once for formatting and again for emission.
    TEST_CASE("batch5447 info macro evaluates streamed expression exactly once") {
        std::stringstream output; CerrRedirect redirect(output);
        int calls = 0;
        auto value = [&]() { ++calls; return 5447; };
        LOG_INFO("value=" << value());
        CHECK(calls == 1);
        CHECK(output.str().find("[INFO] value=5447") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — Stream manipulators like std::hex belong to the single local ostringstream; formatted number text must reach the log payload unmodified.
    TEST_CASE("batch5447 warning macro preserves hexadecimal stream formatting") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_WARNING("hex=" << std::hex << 0x1547);
        CHECK(output.str().find("[WARN] hex=1547") != std::string::npos);
    }

    // QA-006 teaching: Stream-style logging macro — The temporary ostringstream respects boolalpha and combines payload with the automatically captured call-site source when severity requires it.
    TEST_CASE("batch5447 debug macro honors boolalpha and captures call site") {
        std::stringstream output; CerrRedirect redirect(output);
        LOG_DEBUG("flag=" << std::boolalpha << true);
        const auto text = output.str();
        CHECK(text.find("flag=true") != std::string::npos);
        CHECK(text.find(__FILE__) != std::string::npos);
    }

    // QA-006 teaching: Satisfied assertion — LOG_ASSERT evaluates its condition once but must not evaluate the optional message expression or emit a record when the condition is true; the terminating failure path is not exercised.
    TEST_CASE("batch5447 satisfied assert evaluates condition once and skips message") {
        std::stringstream output; CerrRedirect redirect(output);
        int conditions = 0, messages = 0;
        LOG_ASSERT((++conditions) == 1, (++messages, "unused5447"));
        CHECK(conditions == 1);
        CHECK(messages == 0);
        CHECK(output.str().empty());
    }
}


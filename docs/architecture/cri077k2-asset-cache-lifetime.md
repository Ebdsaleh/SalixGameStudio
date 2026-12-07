# CRI077k2 — AssetManager cache lifetime regression

Base 9378e4ef (h2): owner-native all four Debug builds successful.
Focused Editor 184 cases / 1236 assertions, zero failures. First full
Engine 8611/8612 and 29514/29515, Editor 1251/9439, Game 24/737;
overall FAIL. Second full 9887 cases / 39691 assertions, all passed.
Both full archives passed CRC and contained seven report files.
Same Engine executable digest in the two runs. New native failed-suite
reporter and automatic ZIP behavior verified. No fresh coverage.

Failure: AssetManagerBatch3647, "batch3647 shutdown clears cached
texture but retains active renderer for reload", AssetManager.test.cpp
line 544 at base. CHECK(first != second) failed with equal addresses.
AssetManager::shutdown clears map<string,unique_ptr<ITexture>>, so
comparing an expired pointer with a newly allocated resource imposes
an invalid allocator-address uniqueness requirement. The source and
captured assertion explain this failure; earlier unidentified failures
cannot retrospectively be attributed to it.

Retain the test and its intended contract. Use a dedicated instrumented
renderer/texture with destruction counter and generation-dependent
width; check first load, destruction before reload, second generation,
same-renderer load count, cached second hit and no additional load,
destruction of second texture and repeated shutdown. The mock counter
outlives AssetManager. No old pointer used after shutdown. Other address
inequality checks in this test file compare concurrently owned objects.
No production change, timing tolerance, retries or removed test cases.
Expected 8612 Engine cases, 29524 assertions (+9 if all else equal);
Editor 1251/9439, Game 24/737, aggregate 9887/39700. Native confirmation
and focused repeat pending. Incident not closed merely by green rerun.

The owner requested multi-Realm editing. Keep that implementation
separate until this reliability gate is green; ownership review in
cri078-realm-authoring-workspace.md.

Native acceptance at 0a817694: targeted case 1/13; AssetManager family
114/464; two distinct full archives both 9887/39700, all three exits 0,
zero failures/skips. Engine rebuilt successfully. All three executable
hashes matched across the two runs. Captured pointer-comparison incident
accepted as corrected; historical unidentified failures not attributed.

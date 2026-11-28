# Work65 — جداول الصوت الأصلية: تشخيص مصحح

- مراجعةexploreالموازيةread-onlyللمصدرالمولدالخاصصححتWork53: `001480F0/001417B0` reset/teardownلاload؛ `00141560`tablebindingمنcaller`00147FD0`. لاgeneratedbodiesنُشرت.
- سجلاتentries12بايتومؤشرالمدخلفيأولكلمة؛ auditالقديمcount*4/table+4*iكانخاطئًا. صُححفي`objective-probe.cpp`و`private-audio-pool.inc`المؤلفينخصوصيًا، وتغيّرmarkerLOADإلىRESET.
- `PrivateAudioPoolExercise` يبنيwrappers/banksدونentrycollectionconstruction/binding؛ لااستقلالسلاحمنmanager-membershipوحدها. لاborrowلمداخلP1mutableولاإلغاءصوتكحل.
- أضيفتأداةالاستعادةالعامة`sound_audit_correction.py`علىالكودالمؤلففقط، مع3testsللـanchors/رفضdriftبلاكتابةوstride12vs4. كلهاPASSوطابقتالملفينالخاصينبعدالتصحيح.
- بدأPICbuildخاصمعJava-hostedlinkإلىprivate-audio-entry-audit.so؛ logخاص`/tmp/opencode/bo-audio-entry-audit-build.log`. لاcompileأوruntimeنجاححتىالإشعار.
- مراجعةread-onlyموازيةتتبعconstructor/allocatorللمداخل؛ لاguestcallsجديدةأوتفعيلproduction. زوجالمحاكيات46193095748على82f1e62جارٍبشكلمنفصل؛ لاخلطبيندليلقديمAPKومحولالصوتالجديد.

التاليbuildresultثمأدلةpublication/provenanceعندالحدالطبيعيوزنادطبيعيبعدامتلاكentryrecordsمستقلة. [الخريطة](../../docs/ORIGINAL_SOUND_ENTRY_PUBLICATION_WORK65_AR.md).

اكتملالفاحصread-onlyمنالعاملواختباراته، ثممراجعةالأبصححتmaskالحجزإلى1لا2معtestيفرقالمسكين. اجتازC++ASAN/UBSAN/Werrorمحليًا. أضيفobserverincعاممنكودنايراقبnatural00152180قبل/بعد(الأصلمرةواحدة)وبعدbindingالمرصود00141560، تفعيلهenvauditفقطوحد12passes؛ لادعوىstablelifetimeوتظلfalse. أداةالاستعادة--observeمعregressionpreserveonce/refusereinstruments.

بناءPICللنسخةprivate-sound-slot-observer.soنجح50/50. المحاولةالأولىexit1/frames0لأنJVMAndroidnamespaceرفضloadمن/tmp. أعيدالمشغلبنسخةsoمؤقتةبـ`/data/data/com.termux/files/usr/tmp`معXcheckjni/Xint/SerialGCوحد120s، تُحذفنسختهالمؤقتةفقطبعدالتشغيل. لاP2اُنْشئبهذاالمسارولاaudio-bypassمفعّل؛ رصدطبيعيP1لبناءالمداخل. النتيجةمعلقة.

بدأعاملgeneralمصرحضمنالمسارالموازيملفينجديدينفقط `original_sound_slot_audit.hpp` و`test_original_sound_slot_audit.cpp`: snapshotread-onlyبـmembership/alignment/12stride/flags/voice/duplicate/overflowcountsonly، lifetimeProvenfalseدائمًا. tests/ASANمعلقةحتىرسالةالعامل؛ لاintegration/runtimeguestدعوىبعد.

اكتملPICbuildبنجاح: `BO_PRIVATE_ANDROID_HOST_COMPILED 50 of 50`، sharedlibraryموجودة16,633,112bytes. لاتشغيلزنادجديدبعد. تتبعالمصدرأوضحأن00152180يحجز37manager-slotsبحجم0x54باستدعاءavailabilityvtable+18؛ لاهيheapobjectsجديدةلكلمدخل. helper000BA6B0EBXmanager/EAXslotلكنبناءP1يدمجالحجز، فالـhookعليهغيركافٍ. record+0slotpointer/+8zero، +4لمتثبتدلالته. عمرmanagerوعمرreservationمنفصلانولاتزالreleasecontractمطلوبة. مراجعةmetadataالأصليةلرصدmembershipعلىالحدالطبيعيجارٍ.

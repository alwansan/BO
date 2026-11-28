# Work60 — جسر صلاحية الحدث عبر JNI حقيقي

## تحقق إضافي — 2026-11-28

### بدء الجمع الحي — نتيجة التشغيل معلقة

### النتيجة النهائية للجمع الحي — نجاح محدود بالمختبر

#### تشغيل إضافي للإلغاء — معلق

#### عمر الجزء عند restart — تشغيل معلق

#### حدث TLS محتفظ عبر restart — معلق

#### ضغط المنافسة في قفل الإنتاج — اصطناعي محدود

**اكتمل اختبار التداخل حول الكاتب الأصلي بنجاح:** build50/50، exit0/minimum_frames2340، signals[]؛ TLS/JNI delivered، `ORIGINAL_WRITER_CONTENTION_NO_OVERLAP`، lease/readback1/1، `CONTENTION_GENERATION_QUARANTINED` وNO_REPLAY، ثم `CONTENTION_COLLISION_AFTER_REVOCATION_VERIFIED` وCOLLISION_MISS_AFTER_WRITER. SHA256 العلامات `09b5dfaea3cef4f0cda49596acacf1f2bb3e3d55634d2f3f52ed3128d7423747`. اجتاز parser وغياب native-method/modified-handler warnings المفحوصة.

يثبت ذلك أن المنافس على قفل الإنتاج لا يدخل خلال damage/readback الأصليين، وأن إبطال الجيل بعد خروجه يعزل الحدث. callback المنافس مجرد Mutation ولا ينفذ جسم link/unlink الأصلي؛ لا يثبت اعتماد callback أصلي على خيط آخر أو انعدام deadlock في جميع مسارات المحرك. production writer/pads تظل غير مفعلة، ولا هاتفين أو APK جديد.

المحاولة الأولى حول الكاتب الأصلي: build50/50، exit159/minimum_frames780، signals[]؛ live event وORIGINAL_WRITER_CONTENTION_NO_OVERLAP وlease/readback1/1 وCONTENTION_GENERATION_QUARANTINED/NO_REPLAY ظهرت. فشل التحقق الختامي القديم لأنه يستعمل IsOriginalPartDepletion الذي يشترط نفس الجيل، بينما publisher المنافس أبطل الجيل عمدًا. أبقي هذا الشرط للمسار العادي، وأضيف فرع contention فقط يشترط generation أحدث مع تطابق unit/object/record/part/index/count وصحة0 وdescriptorMAX ونتيجة world-ray miss وعدادات ray السابقة نفسها. يصدر علامة مستقلة `CONTENTION_COLLISION_AFTER_REVOCATION_VERIFIED` بدل ادعاء same-scope verification. بدأ rebuild/retry؛ لا نتيجة قبول نهائية بعد.

بدأ اختبار `BO_PRIVATE_PROP_WRITER_CONTENTION=1` في مختبر الكاتب الأصلي Java-hosted/TLS/JNI. داخل callback lease يطلق worker يطلب Mutation على نفس OriginalUnitPublications؛ writer ينتظر فقط إشارة attempted الذرية، وليس إكمال worker، ثم يستدعي damage الأصلي ويقرأ الجزء. flag داخل النطاق يتحقق من عدم دخول publisher أثناءه، ويُخفض قبل خروج callback. بعد عودة TryWithGeneration فقط يحدث join، ويتحقق من نجاح الكاتب/lease ودخول publisher دون overlap وتغير الجيل. ApplyPart يجب أن يعزل النتيجة عند إعادة resolve بذاكرة الجيل الجديد، ولا يعيد الكاتب. parser يتطلب `PROP_ORIGINAL_WRITER_CONTENTION_NO_OVERLAP` و`PROP_CONTENTION_GENERATION_QUARANTINED` مع readback والتصادم وغياب native/handler warnings.

البناء والتشغيل معلقان. callback المنافس اصطناعي لا يستدعي unlink/link الأصليين؛ الاختبار سيجمع الكاتب الأصلي مع القفل الحقيقي لكنه لا يثبت lock-order أو أن callback أصليًا لا ينتظر خيطًا ممسكًا بالقفل. لا تفعيل production أو APK acceptance من هذا وحده.

أضيف `test_original_publication_concurrency.cpp` ويستعمل OriginalUnitPublicationActivity نفسه،512دورة. يطلق publisher أثناء write lease، ويتحقق أنه لا يدخل حتى نهاية writer/readback الاصطناعيين؛ join خارج lease فقط، ثم يرفض تطبيق الجيل القديم بلا writer. في الاتجاه الآخر يُمسك publisher النشر ويتأكد المتقدم من رفض فوري للتطبيق وعدم Generation صالح، ثم ينتظر تحريره خارج التطبيق. نجح clang++ مع -Wall/-Wextra/-Werror/-pedantic وASAN/UBSAN وtimeout30s: `PUBLICATION_CONCURRENCY_STRESS_PASS iterations=512 overlap=0 stale_writes=0`. LSAN معطل محليًا لبيئة Android، لا sanitizer warning مُرصد.

أضيف الاختبار إلى source preflight؛ CI لم يُتحقق بعد. لا original callbacks أو native damage writer في هذا الضغط؛ لا يختبر callback يعتمد على خيط آخر قد ينتظر publication mutex. التالي تداخل مضبوط حول الكاتب الأصلي، ثم عزل خطر lock-order ومنافسة الأصل قبل الإنتاج. لا تُفتح بوابة writer من هذا الاختبار وحده.

اكتمل التكراران دون تغيير المكتبة بنجاح: الأول exit0/minimum_frames1800 وowner counts[3,1049,2] وSHA256 `66c152f228e349c708929382496af08d4bc2df17ac6b0ff41cefcab7877fa98d`؛ الثاني exit0/minimum_frames960 وcounts[3,180,2] وSHA256 `a8ca762f84abb58d445298b943706b55803d3c9fc2631b7d0160a5842ce62941`. كلاهما أظهر checkpoints1..5 وretained-before-reload وrejected-no-write وstale-lease-rejected/current-accepted وsame-address1/1. اجتاز parser وتحذيرات JNI/handler المفحوصة. ثلاث نجاحات حالية لا تفسر الإجهاض السابق ولا تبرهن جميع تداخلات callbacks؛ التالي concurrency قبل أي تفعيل إنتاج.

**نجح التشغيل الحالي:** build50/50، relink exit0/minimum_frames1800؛ ظهرت `PROP_TLS_EVENT_RETAINED_BEFORE_RELOAD` قبل lifecycle2132/2133، ثم `PROP_RETAINED_TLS_RELOAD_REJECTED_NO_WRITE` و`PROP_RELOAD_STALE_LEASE_REJECTED_CURRENT_ACCEPTED` وإعادة استعمال object/record1/1. شروط C++ أثبتت authority check واحدًا يرفض الحدث القديم دون writer callback، ثم Quarantined عند إدخال launch2 للطابور. owner-thread counts[3,1044,2]، off-thread0 مرصود. SHA256 العلامات `796b2b85dd6d85f7255d14cbebdb3b89b5d957caf7c1ea85d57723ad64961c3a`. اجتاز parser وغياب تحذير native method وتغيير handler المفحوصين.

لا تعتبر checkpoints علاجًا للإجهاض السابق: السبب لم يُحدد، وتشغيل واحد ناجح لا يثبت الاستقرار. يلزم إعادة bounded repeat واستقصاء أي exit-6، ثم concurrency stress. الكاتب في مسار رفض retained-event مجرد عداد وصول يفشل، لا الكاتب الأصلي؛ لا وصول إليه حدث، وهذا هو شرط الاختبار. النتيجة تبقى مختبرًا واحدًا لا Activity هاتفين أو production readiness.

المحاولة الثانية بعد حفظ signal handlers: build50/50، exit-6/minimum_frames780؛ lifecycle2130/2131 والهوية المؤلفة وJVM_READY ظهرت، لكن retained-event لم يظهر. لم يوجد hs_err في مجلد التشغيل. أضيفت `PART_JNI_CHECKPOINT 1..5` على stderr بكتابات قصيرة: بدء helper، بعد attach، قبل constructor، بعده، وبعد prepare؛ لا بيانات جزء أو مفاتيح. أضيفت إلى allowlist المشغل، وبدأ rebuild/retry. لا تشخيص سبب الإجهاض بعد ولا نجاح قبول.

المحاولة الأولى: build50/50 ثم timeout124، >=9000إطارًا، صفر lifecycle/retained-event markers؛ فشل parser ولم يثبت السيناريو. أظهر السجل الخاص تحذير JVM بأن InstallAbortTrace في constructor للمكتبة غيّر SIGSEGV handler. أضيف شرط لتجنب هذا المعالج الخاص عندما `BO_HEADLESS_PROP_LIVE_JNI` فعّال، مع إبقاء JVM مالك إشاراته، وشرط parser يرفض `Handler was modified!`. بدأ rebuild/restart مجددًا، والنتيجة معلقة. سبب عدم بلوغ scene markers غير محسوم؛ إصلاح المعالج ليس برهان السبب. حدود نتائج JNI السابقة: كان runner يرفض WARNING in native method فقط، لا هذا التحذير؛ لا يصح ادعاء غياب جميع تحذيرات JVM في النتائج القديمة.

أضيف `PrivatePartAuthorityFixture.originalReloaded()` لإبلاغ RoomSession عن original episode2 فقط بعد رصد relink الأصلي. عند أول authored identity في private-probe، يختار helper جزءًا حيًا بصحة صالحة ويرسل بياناته عبر JNI→host→TLS→guest ثم يحتفظ بـinbox دون تطبيق. بعد restart/relink، callback يبلغ Java بالمشهد الجديد، ثم يحاول تطبيق الحدث القديم بنفس match القديم لعزل أثر فحص JNI؛ يشترط Rejected وwriter-callback0 وauthority-check1. بعد ذلك يمرر match episode2 للطابور ويشترط Quarantined بلا writer. Sample يستعمل المحرك الحقيقي، وwriter اختبار مُعد لعدّ الوصول فقط ويفشل؛ لا كتابة أصلية في هذا السيناريو.

أضيف مسار Java-hosted في private-prop-identity-run.py مع parser صارم لعلامتي `PROP_TLS_EVENT_RETAINED_BEFORE_RELOAD` و`PROP_RETAINED_TLS_RELOAD_REJECTED_NO_WRITE`، وغياب JNI warning. بدأ strict Java compile ثم PIC build ثم restart تحت150ثانية للمحرك؛ النتائج معلقة. لا تعادل fixture source notification باستدعاء Activity Android، ولا تعلن الإنتاج أو APK.

**اكتمل بنجاح:** build50/50؛ relink exit0/minimum_frames960؛ lifecycle2130→2131→2132→2133، `PROP_RELOAD_STALE_LEASE_REJECTED_CURRENT_ACCEPTED` و`AUTHORED_PROP_RELINK_PUBLICATION_REVOKED 1 1`. نفس عنواني object/record أُعيدا لكن الجيل اختلف، وcallback القديم لم يدخل، والحالي دخل مرة. counts للـunlink/poll/link على owner thread [3,181,2]، قبل الارتباط/خارج الخيط0. SHA256 العلامات `b5306297abf59f83a24691490c839d095183e63c84a23dd6b67d5cdb1e5a0388`. هذه مشاهدة restart واحدة وليست concurrency proof أو FIFO حي عبر reload. لا production activation.

أضيف تحقق في private objective-probe.cpp عند relink الأصلي: احتفاظ `firstHandle.generation` قبل unload، وresolve لاحق لنفس authored key، ثم TryWithGeneration القديم يجب أن يرفض دون دخول callback، والحالي يقبل callback واحدًا. لا كاتب لعبة داخل callback. private-prop-identity-run.py يمرر opt-in publication serialization ويتطلب marker `PROP_RELOAD_STALE_LEASE_REJECTED_CURRENT_ACCEPTED` مع تقرير reuse وthread counts. بدأ `campaign-work60-reload-lease` build ثم restart بحد600ثانية للسلسلة و120ثانية للمحرك. النتيجة معلقة.

حد الدليل المهم: رفض handle/generation قديم لا يثبت أن FIFO event قديم يعاد حله للمرة الأولى بعد reload سيُرفض. لا يجوز استعارة هذا الاختبار لادعاء إبطال الحدث الحي؛ يلزم تحقق episode/ticket والطابور عبر reload أيضًا. لا كاتب إنتاج أو phone trial.

**اكتمل الزوج البديل بنجاح:** build50/50؛ pre-write exit0/minimum_frames1620/signals[] مع delivered و`PROP_LIVE_ABORT_BEFORE_WRITE_REJECTED` ودون WRITE_LEASE_READBACK. SHA256 `8a81005b0de37bc759f482ba1f2cadd06d16c94601f4d041b891ec0915ae90f6`. post-readback exit0/minimum_frames1680/signals[] مع delivered وlease/readback1/1 و`PROP_LIVE_ABORT_AFTER_READBACK_QUARANTINED` وNO_REPLAY وتحقق التصادم hit→miss. SHA256 `c70be910935ce8af0402005a29da41eba095a9573fad6baf226e3decb430829e`. اجتاز parser الصارم وغياب تحذير JNI المفحوص دون تخفيف الشروط. إصلاح إخراج العلامات لا يحسم سبب stdout غير النصي في المحاولة السابقة. التالي اختبار unload/reload مع الحدث الحي وعمر publication؛ لا تفعيل كاتب الإنتاج أو ادعاء هاتفين.

المحاولة الأولى pre-write: build50/50، exit0، >=1440إطارًا، بلا writer marker. فشل parser لأن `PROP_LIVE_JNI_TLS_EVENT_DELIVERED` غائب، و`PROP_LIVE_ABORT_BEFORE_WRITE_REJECTED` موجود مرة داخل سطر غير نصي لا يطابق allowlist. لا نجاح معتمد ولا post-readback run (توقف التسلسل). أُبقيت شروط parser نفسها، واستُبدلت علامتا delivered/rejected بـwrite syscall واحد مع newline وفحص طول الكتابة؛ لا يُقبل الخطأ باعتباره نجاحًا. بدأ rebuild ثم الزوج مجددًا. سبب اختلاط stdout غير محسوم؛ لا تُستنتج سلامة ذاكرة المحرك من تعديل وسيلة إخراج العلامة.

أضيف `BO_PRIVATE_PROP_ABORT_BEFORE=1`: callback يرسل ABORT حقيقيًا عند أول فحص تفويض؛ يلزم Rejected بلا استدعاء الكاتب ويخرج exit0 بعلامة `PROP_LIVE_ABORT_BEFORE_WRITE_REJECTED`. المشغل يرفض وجود أي WRITE_LEASE_READBACK هنا، ولا يطلب تغير تصادم من عملية لم تُكتب.

أضيف `BO_PRIVATE_PROP_ABORT_READBACK=1`: NativeIO يعد عينات الجزء بعد الكاتب، والعينة الأولى readback داخل lease، والثانية readback الخارجي في ApplyPart. callback التالي فقط يرسل ABORT؛ يلزم `PROP_LIVE_ABORT_AFTER_READBACK_QUARANTINED` وعزل بلا إعادة. لا JNI داخل SampleOriginalPart أو lease. بدأ rebuild PIC ثم الحالتان بالتتابع مع نفس غرفة/JVM والجزء الأصليين، والنتائج معلقة. اختبار عمر unload/reload مع حدث حي يبقى الخطوة التالية، لا يُستنتج من هذين الاختبارين.

اكتمل Java-hosted rebuild50/50 ثم زوج التشغيل بنجاح:

- المطابق: exit0، minimum_frames1440، signals[]؛ `PROP_LIVE_JNI_TLS_EVENT_DELIVERED` ثم `PROP_WRITE_LEASE_READBACK 1 1` و`PROP_TRANSITION_NATIVE_INBOX_APPLIED` و`PROP_TRANSITION_SCOPE_AND_MISS_VERIFIED 1` و`PROP_COLLISION_MISS_AFTER_WRITER`. SHA256 العلامات `bba402c19890173637102b6808d3d64aaa5d8d8ae274d52cf1d1fd0df538ad97`.
- ABORT بعد الكاتب: exit0، minimum_frames2280، signals[]؛ حدث TLS/JNI حي، lease/readback1/1، ثم `PROP_ADAPTER_REVOKED_QUARANTINED_NO_REPLAY`، دون علامة native-inbox-applied، مع تحقق تصادم الجزء بعد الكتابة. SHA256 العلامات `21e13becf384fcfe8b25ecab8010732e8541b2798fb6c197c651ade9698cfbdc`. لا إعادة كتابة ولا rollback.
- مشغل Python تحقّق من غياب `WARNING in native method` مع -Xcheck:jni. الحدث مولّد من الجزء الحالي داخل المحرك عبر host RoomSession وليس تحميل event fixture؛ وسيط ملف Work58 بقي لاختيار نمط consumer لكنه لا يزود قيم الحدث في المسار الحي.
- تثبت النتيجة تركيب مصدر التفويض الإنتاجي JNI مع RoomSession/TLS والكاتب الأصلي ضمن publication scope في عملية مختبر واحدة. المشهد المؤهل أصلي، لكن الغرفة وواجهات Activity stand-in داخل المختبر، وليسا جهازين أو Activity Android حقيقية. لا تفعيل تلقائي لكاتب الإنتاج أو pad readiness.
- أول خطوة: اختبار ABORT الحي قبل الكاتب وبعد readback في هذا المضيف، ثم unload/reload والمنافسة. حدّث production integration فقط بعد هذه الأدلة، ولا تطلب تجربة هاتفين صغيرة من نجاح مختبر الجزء وحده.

نجح بناء PIC: compile50/50 وshared-link exit0، دون إعادة تجميع generated65 أو تعطيل فحوص linker. أضيف JNI `PrivateEngineLauncher.runEngine(String)` في private-jni.cpp يأخذ JavaVM عبر GetJavaVM ثم يستدعي main بصورة المالك الخاصة؛ PrivateStartJavaVm يعيد استعمال JVM القائمة، وpump صار يشترط غياب privateFixture بدل غياب VM. المشغل الخاص ينسخ المكتبة إلى namespace مسموح لمضيف Termux ثم يشغل java مع -Xcheck:jni/-Xint/SerialGC، ويحذف نسخته الخاصة بعد التشغيل. بدأ rebuild مع entry ثم المطابق وبعد نجاحه ABORT بالتتابع. النتيجة معلقة، ولا يجوز مساواة الربط بنجاح المحرك أو الهاتف.

نتيجة shared-link بالقائمة الصحيحة: compile50/50 ثم linker failed مع R_AARCH64 relocations غير مناسبة لـshared library في host/dispatch.o وshaders.o؛ يطلب -fPIC. أضيف مسار `host-pic` مستقل إلى build-host.py و-fPIC فقط عند `BO_PRIVATE_JAVA_HOSTED_LINK`. بدأ البناء البديل بحد600ثانية؛ لم تُحذف الكائنات التنفيذية أو generated65 القديمة. لا نتيجة shared-link بعد؛ لا تفترض PIC للكائنات المولدة قبل تحقق الرابط. حُضر Java launcher الخاص `/tmp/opencode/bo-android-campaign.LRBGg5EP/PrivateEngineLauncher.java`، لكن native entry لاستدعاء المحرك واستعمال JVM الموجودة ما زال مطلوبًا بعد الربط.

إعادة SerialGC: build50/50، exit-6 عند >=1620إطارًا، SIGSEGV داخل libjvm خلال JNI_CreateJavaVM حسب stack الخاص؛ لا حدث TLS ولا ABORT (السلسلة توقفت عند فشل المطابق). لذلك لا يزال الجمع الحي غير مثبت. الاتجاه التالي Java→JNI→محرك بدل إنشاء JVM داخل executable المحرك. تجربة ربط shared أولية عبر glob جمعت53كائنًا بما فيها variants قديمة، وفشلت فقط duplicate symbols؛ لم يُحذف أي كائن. أضيف `BO_PRIVATE_JAVA_HOSTED_LINK=1` إلى build-host.py لاستعمال قائمة الخمسين الصحيحة، وبدأ `private-java-hosted-probe.so` بحد600ثانية. النتيجة معلقة. بعد الربط يلزم launcher وJNI entry يستعمل JVM القائمة، ولا إنشاء JVM ثانية. هذا تعديل لمضيف الاختبار فقط، لا APK أو كاتب إنتاج.

وصلت نتيجة المحاولة الأولى: build50/50، exit-6، >=780إطارًا، ولم تظهر `PROP_LIVE_JNI_TLS_EVENT_DELIVERED`. كشف فحص محدود للسجل الخاص HotSpot Internal Error g1PageBasedVirtualSpace.cpp:184 وضمان `is_area_uncommitted` أثناء تهيئة JVM. لا تتعامل مع signals[] هنا كنجاح: exit-6 دليل إجهاض، وقد أعاد JVM ضبط معالج إشارات المختبر. أضيف `-XX:+UseSerialGC` إلى JVM الخاص بدل G1 الافتراضي، مع بقاء -Xcheck:jni والحد128MiB؛ بدأ rebuild ثم المطابق وبعد نجاحه فقط ABORT. لا نتيجة إعادة التشغيل بعد. لا يغيّر هذا إعدادات التطبيق أو صلاحيات الجهاز.

أضيف fixture عام المصدر `coop/lobby/test/PrivatePartAuthorityFixture.java` مع Host/Guest RoomSession وTLS فعليين. بعد تأهيل المشهد الأصلي في مختبر C++ تُنشأ الغرفة على خيط المحرك، وترسل `prepare([I)` هوية الجزء الحي وصحته عبر ناشر المضيف ثم تسحب إطار الضيف14كلمة، وتعيد scope+frame20كلمة إلى C++. لا تُستعمل قيم ملف الحدث القديم عند اختيار المسار الحي. `coopOriginalHostObjectScopeCurrent([II)Z` يستعمل فحص RoomSession الإنتاجي، و`abort()` يلغي من المضيف وينتظر وصول إبطال التذكرة لدى الضيف. هذه غرفة داخل مختبر واحد وليست هاتفين.

في المختبر الخاص أضيف `PrivatePreparePartAuthority` إلى private-jni.cpp مستعملًا آلية JVM الموجودة: طلب الإنشاء على خيط المضيف، ثم attach لخيط المحرك، وإنشاء fixture على نفس خيط RoomSession. private-collision.inc يستدعي دالة JNI الإنتاجية خارج lease؛ عند revoke يرسل ABORT حيًا بعد الكاتب. build/run جارٍ باسم `campaign-work60-live-jni`، بحد600ثانية للبناء+التشغيل، ولم تصل نتيجة بعد. تجميع جميع Java8 core وJava17 fixtures صارمًا نجح بعد إضافة الملف.

متغيرا المشغل: `BO_PRIVATE_PROP_LIVE_JNI_CLASSES=<classes>` و`BO_PRIVATE_PROP_LIVE_JNI_IDENTITY=<test-only.p12>` مع متغيرات Work58 المعتادة و`BO_PRIVATE_CAMPAIGN_NAME=campaign-work60-live-jni`. المخرجات المنتظرة تشمل `PROP_LIVE_JNI_TLS_EVENT_DELIVERED` ثم تطبيق/تصادم، وفي التشغيل الثاني `PROP_ADAPTER_REVOKED_QUARANTINED_NO_REPLAY`. لا تعتمد النتيجة قبل فحص exit/signals وJNI warnings. ملف Java أصبح في المستودع لا مسار private القديم.

اكتمل الإلغاء بعد الكاتب: exit0، minimum_frames1680، signals[]؛ `PROP_WRITE_LEASE_READBACK 1 1` و`PROP_ADAPTER_REVOKED_QUARANTINED_NO_REPLAY`، مع نجاح التصادم بعد الكتابة وعدم صدور `PROP_TRANSITION_NATIVE_INBOX_APPLIED`. SHA256 للعلامات `4726cd979cfa8f31aeabc516b802b62f2fc96eb64d283e09cd007e9407c5bacb`. لا rollback: تغير الجزء قبل الإلغاء لكن الطابور عُزل ولم يكرر الكاتب. مصدر الإلغاء callback خاص وليس TLS ABORT حيًا. بهذا ثبت تركيب المحول في المحرك الأصلي مستقلًا عن اختبار JVM/TLS؛ جمعهما بمصدر حي ما زال مطلوبًا قبل الإنتاج.

نتيجة المطابق على مصدر المحول `55365c7`: exit0، minimum_frames780، signals[]؛ `PROP_WRITE_LEASE_READBACK 1 1` و`PROP_TRANSITION_NATIVE_INBOX_APPLIED` و`PROP_TRANSITION_SCOPE_AND_MISS_VERIFIED 1` و`PROP_COLLISION_MISS_AFTER_WRITER`. تحقق تصادم الجزء قبل/بعد، وSHA256 للعلامات الآمنة `d17f0ab46c85653978a63acf68624f3cf4e7adc094bf594838716a89672d6f8e`. تطابق hash العلامات مع اختبار Work58 متوقع لأن نفس نتائج التحقق أُصدرت؛ لا يعني أنه تشغيل JNI حي. نتيجة الإلغاء ما زالت معلقة.

اكتمل البناء البديل exit0 و`BO_PRIVATE_ANDROID_HOST_COMPILED 50 of 50`. بدأ تشغيلان مستقلان للمحرك مع scoped publication وfixture TLS السابق: المطابق المعتاد، والثاني مع `BO_PRIVATE_PROP_ADAPTER_REVOKE=1`. حد كل تشغيل125ثانية مع مهلة قتل3ثوانٍ. النتائج معلقة؛ كلاهما يفحص تركيب المحول حول الكاتب الأصلي، لا مصدر JNI حي أو Activity هاتف.

فشلت محاولة البناء الأولى في cheats.cpp لأن قائمة نسخ المختبر لم تحدث `room_original_guest_host_object_witness.hpp` بعد تحديث post-frame witness. أضيفت الترويسة الدقيقة إلى القائمة، وأعيد البناء بحد600ثانية؛ لا تنفيذ للمحرك في المحاولة الفاشلة ولا نتيجة بناء بديل بعد.

بدأ بناء خاص جديد `campaign-work60-authorized-adapter` بعد تركيب `OriginalAuthorizedPartAdapter` حول `PrivatePropPartIO` الفعلي في `/tmp/opencode/bo-android-campaign.LRBGg5EP/private-collision.inc`. فحص التفويض هنا مختبري، لا JNI: الحالة المطابقة تسمح، و`BO_PRIVATE_PROP_ADAPTER_REVOKE=1` يلغي بعد الكاتب ويتطلب Quarantined بلا إعادة. أضيف ترشيح marker وعدّ تحقق إلى private-collision-run.py. البناء جارٍ ولا نجاح runtime مُدّعى. استخدم fixture الثمانين بايت ومسار Work58 وكتابة publication الاختيارية. لا APK أو كاتب إنتاج.

اكتمل preflight46152037974 على `05cdcd4` بنجاح: المخرجات تثبت modes0/1/2 و`REAL_JNI_TLS_AUTHORITY_ALL_PASS`. لا تشمل الحالة الرابعة الأحدث.

أضيف محليًا محول أجزاء فقط `OriginalAuthorizedPartAdapter` يجمع NativeIO المقيد مع استعلام التفويض المستقل، ويرفض عمليات الأشياء الكاملة. اختبارات الحالات الأربع تستعمل الآن المحول نفسه، ونجحت مع JVM/TLS حقيقيين و`-Xcheck:jni`. عمر الجزء والكتابة داخل هذا الاختبار اصطناعيان؛ لم يُثبت تركيب المحول في المحرك الأصلي. استعلام التفويض خارج عمليات NativeIO، وعلى موفر المحرك ألا يحتفظ بقفل النشر بين الاستدعاءات. أول خطوة قابلة للتنفيذ: تركيب هذا المحول في مختبر الجزء الأصلي وتوصيل مصدر JNI حي، ثم فحص الإلغاء والقراءة قبل الإنتاج.

على أساس `e374c87` أضيف `mode=3`: إلغاء القصة الفعلي عبر TLS بعد نسخ نتيجة قراءة الجزء الاصطناعي، وقبل فحص الصلاحية النهائي. نجحت الحالات الأربع محليًا بواسطة `run_original_object_authority_jni.py` مع `-Xcheck:jni` دون تحذيرات؛ الحالة الرابعة تتطلب Quarantined وكتابة واحدة وعدم تكرارها. لا تغيير في كاتب الإنتاج ولا إثبات هاتفين. هذه الدفعة محفوظة محليًا؛ تابع نشرها ثم تركيب محول المحرك مع مصدر التفويض دون JNI داخل قفل النشر.

- أضيف `OriginalHostObjectAuthorityCurrent` إلى شاهد الضيف الموجود، يمرر نطاق المشهد الأصلي وتسلسل الحدث إلى `coopOriginalHostObjectScopeCurrent` بالتوقيع `([II)Z`، ويرفض غياب الواجهة أو فشل JNI. إطار JNI محلي محدود؛ الاستثناء الجديد يُمسح والنتيجة رفض، ولا مرجع Java يبقى بعد العودة. لا يُستدعى تحت قفل نشر الوحدة.
- قارئ `ObserveOriginalGuestPendingPart` في حد الإطار يستعمل هذا الفحص قبل معاينة الجزء المؤلف. الرفض يصدر `ORIGINAL_GUEST_PART_AUTHORITY_CHECK_REJECTED` مرة لكل إطلاق. لا يستدعي هذا المسار كاتب ضرر أو يستهلك حدث الطابور.
- `NativeObjectAuthorityHarness` ينشئ Host وGuest عبر TLS حقيقي وRoomSession الفعليين. إشارات المشهد وقيم الجزء اصطناعية. Java يستدعي مكتبة C++، وهي تستخدم دالة JNI الإنتاجية وتطبق عقد طابور الجزء على مخزن اختبار، لا على اللعبة:
  - `mode=0`: تطبيق مرة واحدة والتحقق ثم إخراج الحدث من الطابور.
  - `mode=1`: ABORT قبل التطبيق؛ رفض، صفر كتابات.
  - `mode=2`: ABORT أثناء الكاتب الاصطناعي؛ عزل وكتابة واحدة، ولا إعادة.
- نجحت الحالات الثلاث مع `-Xcheck:jni` بلا تحذيرات؛ اختُبر أيضًا تسلسل غير مسلّم، رمز تذكرة مختلف، واستثناء Java يفشل مغلقًا. أداة `coop/run_original_object_authority_jni.py` قابلة للإعادة داخل CI ولا تحتاج ملفات لعبة، وأضيفت إلى preflight.
- محاولة تشغيل JVM من executable محلي انتهت بمشكلة tagged-pointer في مضيف Android. استُبدلت باتجاه Java → JNI الصحيح للتطبيق. مكتبة الاختبار المحلية تحتاج مسارًا داخل namespace مضيف Termux؛ لا تغييرات في إعدادات أمان الجهاز. Linux CI يستعمل المسار المؤقت المعتاد.
- أمر محلي: `python3 coop/run_original_object_authority_jni.py --output <new-private-dir> --cxx clang++ --native-library-dir /data/data/com.termux/files/usr/tmp`. في Linux احذف الوسيط الأخير. نجح أيضًا تجهيز المصدر وتجميع وحدات Android السبع.
- **حد الدليل:** لا APK جديد، ولا Activity لعبة حقيقية، ولا كاتب ضيف مفعل. اختبار محرك Work58 منفصل عن JNI/TLS هذا. التالي جمع التحققين في محول تطبيق أصلي محدود، وإثبات العمر والإلغاء/المنافسة قبل التفعيل أو طلب تجربة هاتف جديدة.
- أُعيدت الحالات الثلاث بعد إضافة رفض الواجهة المفقودة وغياب JNI، ونجحت دون تحذيرات. نجح بعدها تجهيز المصدر الستة ووحدات Android السبع. المصدر `05cdcd4` قيد فحص [JNI/source preflight](https://github.com/alwansan/BO/actions/runs/46152037974) و[Android platform](https://github.com/alwansan/BO/actions/runs/46152037931)؛ لا تُسجل نتيجة CI ناجحة قبل اكتمالها.

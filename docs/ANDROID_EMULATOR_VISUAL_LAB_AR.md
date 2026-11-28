# مختبر Android مرئي في GitHub Actions

## توجيه المالك والمراجع

- المالك طلب اختبارات محاكي وصور/فيديو/logs آلية وتقليل تجارب الهاتف، ثم محاكيين إذا أمكن.
- مرجع بنيوي للقراءة فقط: [CP QA](https://github.com/alwansan/CP/tree/qa/visual-smoke-45879366577)، [run46155351614](https://github.com/alwansan/CP/actions/runs/46155351614) على commit `7ddbcf371374d6fda1f63fd5a1a5003a16af7261`؛ jobs visual/performance على API35 نجحت. راجعت workflow الأقدم exact-APK وبيانات التشغيل المذكور؛ لم أنقل ملفات التطبيق أو أصوله، وأداة BO أصلية.
- لدى BO أصلًا [ARM64 JNI smoke45829168176](https://github.com/alwansan/BO/actions/runs/45829168176) نجح على Google APIs30/x86_64/native bridge؛ هذا ليس تشغيل BLACK أو Vulkan أو لعبة كاملة.

## التنفيذ

- workflow يدوي `black-coop-android-visual-lab.yml`، محاكي واحد API30/google_apis/x86_64 وSwiftShader/KVM. الاختيار يحافظ على مسار الترجمة الذي نجح في smoke؛ لا ضمان أداء/رسوم BLACK بعد.
- لتسجيل workflow على فرع التجربة دون تعديل main، تغيير ملف workflow نفسه يشغّل baseline المثبت أيضًا. تغييرات كود اللعبة العادية لا تطلق هذا المختبر تلقائيًا.
- APK مأخوذ من artifact مشفر لrun محدد، وSHA256 مطلوب بعد فك التشفير. البداية الافتراضية preview46093543219 ذات SHA `d4abb1583c283d55a24322dce41a686fdcbd9b301d8eac263299c459555677d7`، النسخة التي فشلت العالم المشترك سابقًا، وليست نسخة قبول أو إثبات إصلاحات Work62.
- secret `BO_RUNTIME_APK_CMS_KEY` لفك artifact الحالي؛ لا يُطبع أو يُرفع. نفس المفتاح يتيح للمالك فك دليل runtime بعد تشفيره بشهادة مؤقتة من public key المطابق.
- ISO من `BLACK-Arabic/assets/bundle/game.iso/part-*` الذي حدده المالك؛ يعاد بناءه باستعمال record manifest الأصلي والتحقق من الحجم وSHA256، ثم XBE SHA1c5bf… قبل adb push. لا تعديل لصورة المالك، ولا ISO/APK plaintext في artifacts.
- runner يلتقط screencap PNG وUI XML، يحاول اختيار ISO بعناصر معنونة صحيحة فقط دون taps عمياء، ويسجل فيديو60ثانية وصورًا دورية، وlogcat/crash/ANR والسجلات التلقائية إن توفرت.
- كل الصور/الفيديو/raw logs داخل archive مشفر CMS AES256-GCM. artifact العام يحتوي ciphertext وsummary محدودًا (ABI/نتيجة التثبيت/أبعاد الصور وأخطاء عامة)، لا حسابات أو IP أو game bytes. لا generic upload لمسار workspace/raw.

## حدود وخطوات

**اختبار تطبيقين:** `lab_mode=dual` يطلقAVDثانيًا ويجهزAPK/ISOلكلاالمحاكيين، ثمينقرCOOP/HOST/JOINمنالواجهة. localhost24872للضيفيمرعبرADBreverseإلىrunner24873ثمADBforwardإلىhost24872؛ لااختبارLANbroadcastأوVPNهنا. يشترطJOINEDو2/4وSTARTمفعّل، ويجمعصورالطرفينبعده. rawبمافيهعنوانالتجربةوالسجلاتمشفر؛ summaryلاتدّعيsharedgameplay. اختبارworkflowpushيستخدمdual، أماdispatchفافتراضيهbaseline. لايفتحمسارP2/nativegates، ولايحوّلAPKpreviewإلىنسخةقبول.

**أول تحقق مرحلة فعلية:** تشغيل [46190153744](https://github.com/alwansan/BO/actions/runs/46190153744) على `f866640` وصل تلقائيًا عبر SAF→العنوان→القائمة→بدء المهمة→عادي→تخطي الاستعراض إلى منظور اللاعب داخل المبنى الأصلي. راجعت الصورة النهائية: مسدس وHUD صحة/ذخيرة، مع464 عينة أصلية بلاread failures أوFatalSignalمرصود. [تقرير آمن](../memory/evidence/WORK63_ANDROID_FIRST_LEVEL_VISUAL_2026-11-29.json). هذاAPKpreviewقديم علىAPI35/SwiftShader/ARM64translation، محاكي واحد؛ لا يثبت التحكم المستقل أوWork62 أواللعب المشترك. لا تنشرصوراللعبة/السجلاتrawكنصعام.

**المسار الافتراضي الأحدث:** `fixture-provider`، لا root. تجربة46165884207 أثبتت أن ISO المجهزroot غير مقروء للتطبيق بسبب سياقSELinuxstorage_file؛ لم تُغيّر السياسة. مزودDocumentsProviderاختباريread-only يُثبّت كـAPKdebuggableمستقل، وينشئrun-asالISOداخلملفاتهالخاصةويتحققSHA؛ ثم يختارهالتطبيقعبرSAFويستوردبنفسه. هذا يختبرgrants/importالحقيقيينمنمصدرfixture، دونتغييرAPKاللعبة. أوضاعapp-external/rootتبقىلإعادةتشخيصالنتائجالقديمةوليستطريقةقبولأذونات.

في46165247520 نجح تجهيزISO وبصمته على الجهاز، لكن التطبيق بقي في نافذة موافقة التشخيص. runner يختار الآنStart capture داخل packageالاختبار فقط بناء على مراجعة الصورة؛ إذن المالك لجمعتشخيص المحاكي متوفر، وكلrawlogs/probeتبقىمشفرّة. لا تُسجل نافذة الموافقة كرسومات لعبة.

ملاحظة scoped storage: محاولتا shell provisioning قبل/بعدlaunch فشلتا قبلISO. workflow يستخدم الآن `--emulator-root-fixture` لتجهيز بيانات محاكي Google APIs userdebug المملوك للاختبار فقط؛ يرفض serial غيرemulator أوro.kernel.qemuغير1 قبل طلبroot، ويتحققid0. هذا لا يختبر أذونات هاتف حقيقي أوSAF ولا يغير التطبيق؛ تُسجل صفةfixtureفيsummary.

بعد اكتمالrun يمكن استعمال `python3 coop/android_visual_lab/collect.py --run <id> --key <private-key.pem> --output <new-private-directory>` معGH_TOKEN في البيئة لتنزيل الدليل المشفر وفكه محليًا. لا ترفع output/private أو المفتاح إلى GitHub. إن لم يكن مجلدassets موجودًا بعدinstall، شغّل التطبيق مرة ليُنشئ مجلده المدعوم ثم تحقق منه؛ لا تغير أذونات التطبيق لتجاوز ذلك.

نتيجة البداية46163536547: workflow success وAPK مثبت، لكن مراجعة الصور أثبتت بقاء المنتقي؛ **لا تشغيل لعبة مثبتًا**. runner عُدل كي لا يكتفي بنقرة filename. mode`app-external` يجهز ISO في مجلدassets الخارجي المدعوم ويتحقق منSHA داخل الجهاز لتجربة engine/graphics منفصلة؛ mode`saf` لا يزال لاختبار الاستيراد نفسه. `baseline_ready` يتطلب native image open/وجود العملية/مغادرة المنتقي لكنه ليس دليل رسومات أو gameplay دون الصور.

1. أثبت boot/install/import/native graphics عبر الصور الفعلية وفك الدليل محليًا. UI لا يكفي؛ game screen/المشهد يجب مراجعته.
2. عالج ARM64/Vulkan/SAF/التخزين من الأدلة، لا تخفيف بوابات world-sync.
3. ابنِ APK أحدث عند الحاجة؛ تشغيل preview لا يثبت logging fixes أو opt-in writer.
4. بعد تشغيل أصلي مستقر: محاكيان، serialان منفصلان وشبكة مضيف مع forwarding موثّق، host/join/start آليًا. اكتشاف LAN broadcast بين emulator NAT ليس مفترضًا.
5. قبول co-op يتطلب البشر/القتال/العالم المشترك؛ نجاح workflow أو app_process_present لا يثبته.

# Work62 — محول الجزء الاختياري داخل Android

## التحقق

## تشغيل المحول نفسه — معلق

- بعد نجاح المطابق بدأ زوج ABORT لنفس الدالة المدمجة: قبل الاستدعاء تُلغى تذكرة TLS ويشترط Pending1/Poisonedfalse وتطابق sample الجزء كاملًا؛ بعد readback fixture `armAbort(4)` يلغي TLS عند فحص التفويض الرابع داخل ApplyNext ويشترط Poisonedtrue ثم فحوص الصحة/التصادم الأصلية. أداة runner تميز علامتي integrated عن البديل القديم. strict Java ثم build/run بالتتابع جارٍ؛ النتائج معلقة.

**نجح المسار المدمج نفسه:** strict Java/PIC build50/50، exit0/minimum_frames1800/signals[]. STOCK_SCENE_READBACK تقدم `[1,1,1,0,0,0]→[1,1,1,1,1,0]→[1,1,1,1,1,1]` وretained-past-file-window. بعد TLS delivered، checkpoints1..4 أثبتت source-readable/current1/1، inbox0→1→0 وpoison0، ثم `INTEGRATED_ANDROID_PART_ADAPTER_APPLIED` والتحقق الختامي scope/collision hit→miss. SHA256 العلامات `58591da52e4fbc042236d0a8e204dc7937554d36868e2492e4a223e7f6079a00`.

دالة المصدر المجهزة مطابقة لجسم ApplyOriginalGuestPartOnFrame العام (SHA256 `c62875853a74a6777e2bb6a0b03a79e796ad6650c9f3b67f1fc1b3e827a3eedc`). مصدر المشهد native حقيقي ولم يُحقن؛ async fixture سمحت له بالتأهل دون تغيير شروطه. GuestLaunchMatch chronology ما زالت seed مختبريًا، وليست original frontend/Activity حية. لا قبول هاتفين أو APK، والافتراضي معطل. التالي ABORT/reload للمحول ذاته، لا استعارة نتائج البديل القديم.

- نتيجة trace: timeout124/minimum_frames3420؛ STOCK_SCENE_READBACK أولًا `[1,1,1,0,0,0]` ثم `[1,0,1,1,0,0]` مرتين: episode/core-stream/player stability موجودة، resource pair لم يبق صالحًا قبل source-match النهائي. لا تثبت أن TLS هو السبب الوحيد.
- غُيّر fixture في integrated mode فقط إلى state machine `advance()` بين الإطارات (host→join→ticket→attest→commit) بدل انتظار sockets داخل constructor. crypto/keystore/class warming قبل engine main على Java launcher thread، ثم RoomSession bind/advance على خيط اللعبة. لا تعديل أوقات freshness أو native source gates. السلوك القديم غير integrated محفوظ.
- بدأ strict Java compile ثم PIC rebuild/runtime بهذه التجهيزات؛ النتيجة معلقة. frontend chronology و30observations للضيف ما زالا fixture معلنة، ولا APK أو shared world.

- إعادة التوقيت: build50/50، timeout124/minimum_frames5220/signals[]، lifecycle2130/2131 وcontrols متاحة لكن لا geometry/event لأن انتظار NativeModHumanScene لم ينته. لا نجاح؛ هذا يرفض فرضية تأخير TLS وحده.
- فُعّل STOCK_SCENE_READBACK المقتصر على ست booleans في نسخة eye witness الخاصة عند integrated flag أيضًا، مع عينات1/100/140 حتى لو runningfalse؛ لا تعديل qualification. parser يضم هذه العلامة. بدأ rebuild/run trace، والنتيجة معلقة. لا timeout أطول كبديل للدليل ولا حقن OriginalModHumanScenes.

- التشخيص الثاني: exit164/minimum_frames780؛ checkpoints1/2 ترى pending0 poison0 scene-readable0/current0، ثم3/4 ترى pending1 poison0 لكن scene ما زال0/0. إذن المحول رفض قبل writer بسبب غياب المصدر المؤهل عند توقيت الاختبار، لا فشل dequeue أو poison.
- أضيف PrivateEnsurePartActivity يهيئ ويحتفظ بواجهة TLS على خيط الاختبار مرة، ثم PrivatePropCollisionFrame يرجع للإطارات وينتظر Read+Current الحقيقيين من OriginalModHumanScenes قبل geometry/event. لم يُكتب مخزن مشهد ولم تُحذف بوابة؛ GuestLaunchMatch chronology ما زالت fixture معلنة. prepare في fixture يجدد timestamps للهوية نفسها لدى Java بعد الانتظار، لا original episode جديد.
- بدأ strict Java compile ثم PIC rebuild/runtime بالتوقيت المعدل؛ النتائج معلقة. لا native runtime قبول أو APK حتى النجاح.

- المحاولة الأولى: build50/50 ثم exit164/minimum_frames780/signals[]؛ TLS event delivered مثبت لكن integrated-applied غائب. غياب علامة2150/2151 في فحص السجل الخاص لا يكفي لتحديد السبب. لا قبول للمسار.
- أضيفت checkpoints1..4 حول fixture gate/ingest/apply، بقيم pending/poisoned/native-scene-readable/current فقط دون بيانات جزء أو pointers. بدأ rebuild/retry بلا تغيير بوابات الإنتاج؛ النتيجة معلقة. لم يُبنَ APK.

- بدأ PIC build الخاص مع `BO_PRIVATE_INTEGRATED_PART_ADAPTER=1` الذي يضيف compiler macro1 ثم اختبار `private-android-adapter.so` داخل JVM موجودة.
- بعد تحديد الجزء الأصلي وتلقي الحدث عبر RoomSession/TLS/JNI، فرع المختبر يستعمل `GuestOriginalHostObjects()` الفعلي ويستدعي `ApplyOriginalGuestPartOnFrame` من ترويسة Android المجهزة، لا PrivatePropPartIO writer البديل.
- SDL JNI env/activity موجهان إلى fixture أثناء الاستدعاء فقط. يشترط inbox Pending0 وPoisonedfalse، ثم فحوص identity/health/world-ray الأصلية الخارجية. marker المطلوب `INTEGRATED_ANDROID_PART_ADAPTER_APPLIED`.
- **حد مصدر المشهد:** GuestOriginalLaunchMatch يُهيأ كـfixture معلنة من world/level/stage المرصودين فعليًا مع تذكرة غرفة الاختبار التي تنشأ بعد تحميل المشهد، وتُحاكى30 source observations. لذلك لا يثبت التسلسل الفعلي frontend→prepare→running على Android، ولا readiness أو shared world. NativePartIO نفسه ما زال يراجع OriginalModHumanScenes والفحص الأصلي الحي، وJNI rechecks فعلية.
- البناء/التشغيل معلقان. بعد نجاح المطابق يلزم ABORT وreload للمسار نفسه، وتشخيص أي فشل دون فتح بوابة الإنتاج. لم يُبنَ APK.

- اكتمل إعادة default المنفصلة exit0؛ الوحدات السبع كلها PASS. الآن source6/6 وAndroid source units7/7 لكل من default وopt-in؛ هذا syntax frontend فقط، لا libmain link/runtime أو APK.

- على المصدر `3d684e7` نجحت اختبارات source preparation الستة. نجح تجميع syntax Android للخيار1 لكل الوحدات السبع، وتحقق report.json من passed=true وguest_part_apply_compile_opt_in=true و7records وapk_built=false/gameplay_verified=false.
- الوضع الافتراضي اجتاز hooks/d3d8/cheats/options_menu/exit_menu ثم حد120ثانية الكلي أنهى الأمر؛ ليس نجاحًا كاملًا أو compiler failure مثبتًا. بدأ run افتراضي منفصل بحد300ثانية، نتيجته معلقة. لا linking أو Android runtime أو APK من هذه النتائج.

- الأساس6041523، وأدلة المحرك/TLS/العمر والمنافسة المحدودة محفوظة في Work60/61. لا هاتفين أو عالم مشترك أو APK قبول.
- `room_original_post_frame_witness.hpp` يضيف macro `BO_COOP_ENABLE_GUEST_PART_APPLY` بقيمة0 افتراضيًا. عند1 فقط، publication guard يسلسل observed callbacks، وpost-frame المؤهل يستدعي ApplyOriginalGuestPartOnFrame بعد قارئ الجزء.
- NativePartIO يعيد فحص original launch/world/scene/freshness، ويستعمل sample الهوية المؤلفة. writer يحبس TryWithGeneration، يعيد sampling ومطابقة كامل prestate قبل CallGuest001E5070 مع EAX=prop و(partIndex,healthBits,mode1)، ثم يتحقق من depletion داخل lease. OriginalAuthorizedPartAdapter يعيد JNI room scope قبل/بعد عبر ApplyNext الحالي؛ لا JNI أو network waits داخل lease. عدم التأكد يعزل الطابور، لا إعادة أو rollback.
- أضيفت applied/readback2150 وquarantined2151، محدودتان مرة لكل original episode لكل نتيجة، إلى RoomDiagnostics وتجهيز Activity واختبار Android platform. السجل التلقائي الموجود يستقبلهما؛ لا بيانات game/network خاصة.
- prepare_room_network يجهز authorized adapter header، وAPK allowlist يفرض وجودها صراحةً. android_source_units.py يدعم `--guest-part-apply` لفحص syntax للفرع المفتوح، ويصرح بذلك في report؛ لا build/link/APK/run من هذه الأداة.
- بدأ source regression الستة ثم تجميع وحدات Android السبع بالخيار1 ثم0. النتائج معلقة؛ لا نجاح runtime من التجميع. قبل APK يلزم اختبار المحول نفسه لا بديله المختبري داخل التطبيق/المحرك، ومراجعة حدود callback waits غير المغطاة. كاتب default يظل معطلًا وpad gates كما هي.
- أول source regression كشف خطأ ترتيب في fixture (post_frame استُعمل قبل قراءته)، لا خطأ محرك؛ نُقلت assertions بعد قراءة الترويسة وأعيدت السلسلة. نجح اختبار metadata calibration المستقل. CI Android source units صار يفحص الخيار0 والخيار1 ويرفع تقارير syntax فقط، ولا يفعّل خيار APK.

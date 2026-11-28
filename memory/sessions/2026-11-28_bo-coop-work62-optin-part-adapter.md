# Work62 — محول الجزء الاختياري داخل Android

## التحقق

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

# Chat Work66 — ربط التذكرة قبل نداء التحطيم، 2026-11-30

الأساس `abc90d0ab712b13572c9fe3c6ba296d4be84d1d6` مطابق للرأس الحي. CI السابق على 83cbcd0240f78ab842df6bc843090069abc9bff9: 46461769298/46461769196/46461769252/46461769576 كلها completed success؛ job141999629147 سجّل ORIGINAL_HOST_PROP_SOURCE_SCOPE_PASS وREAL_JNI_TLS_INDEPENDENT_FIXTURE_PRESTATE_PASS؛ job141999633810 جمع وحدات Android السبعة بنجاح في الوضعين. لا ربط/تشغيل لعبة.

## المصدر
الدفعة السابقة تربط حدث المضيف بحلقة مشهد محلية قبل النداء. لكن offer القديم يستمد التذكرة الملتزمة في لحظة الإرسال؛ عند ABORT ثم PREPARE/COMMIT جديد داخل نفس original episode لا يكفي ختم الحلقة وحده. هذا ثغرة في الاتساق الزمني، لا دليل أنها وقعت في BLACK أو سبب timeout.

أضيف captureOriginalHostPropTicketFromGameThread: يعيد تسع كلمات محلية فقط من تذكرة host جاهز (epoch, revision, token64, participants, session128). level/stage/episode تُفحص مستقلة. Native ينسخ القيم عبر JNI قبل original، لا references محفوظة، ويعيد قراءة prestate وgeneration والمشهد؛ عند الفشل لا يرسل الحدث. Offer المجهز للإنتاج لا يملك fallback غير scoped؛ Java يقارن التذكرة كاملة تحت RoomSession.lock ويعرض نفس Ticket على TLS الذي يعيد التحقق عند قبول الحدث. لا تغير بروتوكول أو مفاتيح authored، ولا gate أو writer. immediate lab API باقٍ لـhistorical fixtures فقط، ليس دليلاً على host origin. لا تغيير الأصل أو عدد استدعاءاته. JNI capture الإضافي مصدرياً على مساري ضرر مؤهلين؛ تكلفة runtime/lock ordering لم تثبت في اللعبة الأصلية، فلا ندعي نتيجة تشغيل.

## الاختبار
RoomObjectEventTlsTest يرفض capture قبل READY أو guest/wrong scene/episode/foreign thread، null/short/mismatch لكل كلمة، ورفض إرسال guest/foreign. بعد ABORT وCOMMIT جديد، يظل host episode55 كما هو، بينما guest يعاين episode63 اصطناعياً؛ التذكرة القديمة لا تولد حدثاً ولا تستهلك sequence، والتذكرة الجديدة تصل sequence1. marker OBJECT_EVENT_HOST_PRECALL_TICKET_PASS. source preflight يتحقق من JNI signatures والتمرير. CI pending؛ checkout المحلي غير متاح، لا تشغيل محلي جديد. لا أي original inputs/APK/ISO/visual dispatch.

التالي: إغلاق CI ثم دليل مصدر تحطيم مستقل أصلي مأذون، واستمرارية المشهد الأصلية/paired V2 وملكية P2. لا توسعة350ms/30 samples/TTL أو تفعيل guest writer أو تغيير AI/الأصول/الحفظ/POV، لا هاتف جزئي. آخر تشغيل BLACK الثنائي46247006864 غرفة/Start/resources فقط.

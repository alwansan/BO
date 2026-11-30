# Chat Work66 — فصل عنوان مالك الصوت عن نوع السجل، 2026-11-30

الأساس المثبت `ec2212a3291d847ce17962ca8dd77570c888f3ff`، الفرع experiment/black-coop فقط. لا checkout محلي أو ملفات المحرك الخاصة في البيئة الحالية؛ git ls-remote يفشل DNS. لم نستخدم Work/Codex أو نشغّل APK/ISO أو مختبر engine/visual خاصاً.

## إغلاق أدلة الدفعة السابقة
CI على رأس الأدلة 86cbbc1da8731b87869eeadc0284a7aed03ba4bc: 46352224235، 46352224206، 46352224124، 46352224187 جميعها completed success. سجل job141628128194 يحوي OBJECT_EVENT_EXACT_TICKET_FIFO_PASS، OBJECT_EVENT_RELOAD_SCOPE_REJECTED، OBJECT_EVENT_FRESH_TICKET_PASS، OBJECT_EVENT_REAL_TLS_PASS. TLS حقيقي بمدخلات اصطناعية فقط. 46350275678/job141621969393 ناجح على JNI AArch64 مترجم؛ لا BLACK أصلي.

## إصلاح مستقل في P2
كشف audit أن OwnerId(kind,address) يختلف حتى مع نفس العنوان عند تغيير vector kind، وكان releaseThenNewOwner يزيد لذلك. عدادا Work66 التاريخيان 2 و2 ليسا برهان عنوانين مختلفين. فصلنا اختلاف العنوان المرصود عن اختلاف نوع السجل، مع الحفاظ على مطابقة النوع/السجل في انتقالات الحجز والتحرير. V2 marker منفصل، parser يقبل القديم مع وصفه الصحيح ويرفض خلط schema1/2. لا تغيير في wire أو محرك/موارد أصلية أو readiness. اختلاف العنوان ليس برهان عمر allocation أو ملكية لاعب.
اختبارات C++: إعادة استخدام نفس عنوان المالك عبر نوعين لا تزيد عداد اختلاف العنوان؛ عنوان مختلف بنفس النوع يزيده دون زيادة crossKindReuse. اختبارات Python تحفظ schema1 وتتحقق من V2 ورفض الخلط. أضيف تشغيل fixture الفعلي C++ ASan/UBSan إلى harness asset-free. **نتيجة CI الجديدة لم تُرصد عند إعداد الدفعة؛ لا تشغيل محلي مُدّعى.**

## التالي
تحقق من CI الجديد ومن marker TYPED_SOUND_VECTOR_AUDIT_PASS. إثبات P2 ما زال يحتاج attribution للحجوزات 31 المجهولة وrelease للـpool12 وroot/arena lifetime وreservation/restore/fire حقيقي. لا إعادة تفسير الأعداد القديمة كدليل P2، ولا تفعيل writer. دليل استمرارية المشهد الحقيقي وطرفا V2 وordinal/teardown/reuse ما زال محجوباً بدون مدخل مأذون. 46247006864 غرفة/Start/resources فقط. لا تمديد 350ms/30 samples/TTL؛ لا اختبار هاتف جزئي ولا تغيير AI/الأصول/الحفظ/POV.

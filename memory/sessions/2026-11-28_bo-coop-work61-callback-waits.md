# Work61 — رصد انتظار callbacks الأصلية

## النتيجة

- build50/50 ثم relink exit0/minimum_frames960، lifecycle2130→2131→2132→2133؛ الجيل القديم مرفوض والحالي مقبول، والعناوين معادة1/1.
- owner-thread counts للـunlink/poll/link `[3,186,2]`، خارج الخيط0 مرصود. guest wait-import counts داخل أجسامها `[0,0,0]` لواجهات الانتظار/التأخير الست المحددة.
- SHA256 العلامات الآمنة `680a991efe1f73f159801f597ebedab52bc2bf50e1cc84bf5bfb015efbd70358`. تحقق timestamp أن objective-probe.o وxboxkrnl.o وcheats.o أعيد تجميعها بعد مصادر instrumentation النهائية. stack نوع callback bounded32 يحافظ على النوع عند التداخل.
- هذه مشاهدة restart واحد فقط؛ لا إثبات host waits أو كل مسارات المحرك، ولا تفعيل كاتب الإنتاج أو APK. التالي source-backed host wait/lock-order coverage أو تجنب احتفاظ callback بالقفل عبر جسمه الأصلي قبل اختيار نمط الإنتاج.

- الأساس العام `a8f7e9a`؛ نجاح writer contention وTLS/JNI وreload محفوظ في Work60. كاتب الإنتاج غير مفعل.
- أضيفت instrumentation خاصة في objective-probe.cpp: depth/kind محليان للخيط حول أجسام callbacks الأصلية unlink001EB1F0/poll001EB7F0/link001EB440، وعداد wait لكل نوع. لا عناوين أو قيم انتظار تُصدر.
- build-host.py يضيف enter/leave حول __imp الأصلية فقط داخل staging، ويضيف مراقبًا إلى ست guest imports في SDK الخاص: KeDelayExecutionThread، NtWaitForSingleObject/Ex، NtWaitForMultipleObjectsEx، KeWaitForSingleObject/MultipleObjects. كل import ينفذ الجسم الأصلي بلا تغيير.
- private-prop-identity-run.py يضم `UNIT_PUBLICATION_WAIT_COUNTS kind count` إلى allowlist. بدأ build ثم restart أصلي تحت opt-in publication serialization، باسم `campaign-work61-callback-waits`؛ النتيجة معلقة.
- الحدود: هذا يرصد guest wait imports المحددة داخل callbacks فقط؛ لا المضيف المباشر أو locks غير المستوردة أو waits الأخرى. depth/kind مناسب لمسار الرصد الحالي، ولا يثبت تعميم جميع حالات التداخل/الاستثناءات. لا تعتبر counts صفرًا برهانًا عامًا ضد deadlock.
- التالي فحص المخرجات، وتوسيع تغطية الانتظار بناءً على مصدر SDK ثم اختيار نمط دمج لا ينتظر JNI/network داخل lease. لا APK هاتفين حتى توجد تجربة مدمجة مفيدة، وسجلاته التلقائية تبقى مطلوبة.

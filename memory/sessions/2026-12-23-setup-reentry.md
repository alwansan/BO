## 2026-12-23 UTC — حماية استعادة اللاعب الأول

نجحت فحوص [Android](https://github.com/alwansan/BO/actions/runs/51233200965) و[المصدر](https://github.com/alwansan/BO/actions/runs/51233201030) و[المحاكي الاصطناعي](https://github.com/alwansan/BO/actions/runs/51233200933) و[المختبر](https://github.com/alwansan/BO/actions/runs/51233201010) و[UDP](https://github.com/alwansan/BO/actions/runs/51233200983) على 61f01d3. تطابقت بصمة التجهيز بعد تحويل نهايات الأسطر.

فشل اختبار رفض الإطار 10 من داخل الإطار 1 قبل الإصلاح. يحجز الجدول الآن المثيل طوال الاستدعاء ويحفظ قائمة المحولات بالقيمة. فشل التحقق بعد استعادة P1 يعزل السياق دون إعادة الاستعادة. نجحت اختبارات ASan وUBSan و19 اختبار تجهيز. [الدليل](../evidence/2026-12-23-setup-reentry.json). لا تفعيل حي.

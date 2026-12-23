## 2026-12-23 UTC — عمر وحدة التحكم ومصدر الإدخال

نجحت فحوص 180bef3: [UDP](https://github.com/alwansan/BO/actions/runs/51251473574)، [Android](https://github.com/alwansan/BO/actions/runs/51251473751)، [المصدر](https://github.com/alwansan/BO/actions/runs/51251473685)، [المسارات](https://github.com/alwansan/BO/actions/runs/51251473596). كان [357](https://github.com/alwansan/BO/actions/runs/51251223175) يجمع مصدر c37e2cc عند التحقق.

فشل رفض تغيّر جيل التحكم داخل تهيئة العرض على الأساس. يثبّت المحول الآن جيل وحدة التحكم ومصدرها قبل الربط. نجحت 134 حالة ASan وUBSan و19 اختبار تجهيز. اختُبر ترتيب الاستدعاءات الثلاثة بمعاملات اصطناعية وتوقّف الاستدعاء التالي عند فقدان المورد. [الحدود](../evidence/2026-12-23-human-lifetime.json). ما زال مصدر عمر الكائنات داخل المحرك غير مثبت.

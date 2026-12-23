## 2026-12-23 — موارد اللاعب أثناء تبديل الكاميرا

نجحت فحوص [المسارات](https://github.com/alwansan/BO/actions/runs/51248470217) و[Android](https://github.com/alwansan/BO/actions/runs/51248470210) و[UDP](https://github.com/alwansan/BO/actions/runs/51248470149) و[المصدر](https://github.com/alwansan/BO/actions/runs/51248470144). تحققت صلاحية شهادة المختبر واستمرارية المفتاح. انطلق [357](https://github.com/alwansan/BO/actions/runs/51251223175) مرة واحدة عند c37e2cc، ونجح المراقب. افحص المرشح 158311222642 مقابل [بصمات البناء](../evidence/2026-12-23-controller-readback.json).

بعد مصدر البناء أضيف فحص مستقل لعمر أربعة موارد للمشهد وخمسة للاعب مع بقاء شرط كاميرا P1 عند تبادل الممثل. فشل اختبار رفض الدخول على الأساس. نجحت 50 حالة معزولة و19 اختبار تجهيز بعد الإصلاح. [النتائج والحدود](../evidence/2026-12-23-camera-lifetime.json). لم يُفعّل لاعب إضافي.

## 2026-12-23 — فحص ARM64 عند bfa8ca1

نجحت فحوص [UDP](https://github.com/alwansan/BO/actions/runs/51295990191)، [المحرك](https://github.com/alwansan/BO/actions/runs/51295990242)، [المسارات](https://github.com/alwansan/BO/actions/runs/51295990429)، [وحدات Android](https://github.com/alwansan/BO/actions/runs/51295990196) و[التجهيز](https://github.com/alwansan/BO/actions/runs/51295990234). تطابق 138 مسارًا و39 بصمة مع [سجل ResetFrame](../evidence/2026-12-23-reset-frame.json).

تكرر خطآ الاستيراد من [فحص ARM64](https://github.com/alwansan/BO/actions/runs/51295990193/job/158458729917) في مجلد معزول يحوي ملفات القائمة القديمة وحدها. أضيف world_windows.py إلى قائمة التنزيل ومحفز التشغيل. نجحت مجموعتا 5 و51 اختبارًا محليًا. يلزم التحقق من JNI على المحاكي قبل البناء. لا تغيير في مصدر اللعبة أو معيار الحركة.

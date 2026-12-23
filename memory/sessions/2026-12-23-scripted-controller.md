## 2026-12-23 UTC — حماية حالة التحكم أثناء المشاهد

نجحت فحوص abf05ef: [Android](https://github.com/alwansan/BO/actions/runs/51262436928)، [UDP](https://github.com/alwansan/BO/actions/runs/51262437153)، [المصدر](https://github.com/alwansan/BO/actions/runs/51262436979)، [المسارات](https://github.com/alwansan/BO/actions/runs/51262436889). بقي [زوج 358](https://github.com/alwansan/BO/actions/runs/51261520308/job/158344525591) جاريًا عند التحقق.

ينسخ مرجع PC عند `actor+0x800` نطاقًا بطول `0xE0` ويقرأ علمًا عند `actor+0x8D1`. فشل اختبار الرابط الأول بعد نطاق `0xB0` القديم. بعد الإصلاح رُفضت الكلمات الاثنتا عشرة الإضافية كل على حدة، ورُفض دليل عمر أقصر من النطاق. نجحت [الاختبارات](../evidence/2026-12-23-scripted-controller.json) ومخصّص SDK الفعلي مع تهيئة الترجمة المحلية الموضحة في [جلسة المشغّل](2026-12-23-launcher358.md). لا تغيير لسلوك الفيلم أو التفعيل في اللعبة.

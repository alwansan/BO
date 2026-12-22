## 2026-12-22 — تبديل مصدر التحكم واستعادته

نجحت فحوص c6ecebc [الأول](https://github.com/alwansan/BO/actions/runs/51137967337) و[الثاني](https://github.com/alwansan/BO/actions/runs/51137967243) و[الثالث](https://github.com/alwansan/BO/actions/runs/51137967279) و[الرابع](https://github.com/alwansan/BO/actions/runs/51137967396). ظل [زوج 353](https://github.com/alwansan/BO/actions/runs/51136622147/job/157921108989) قيد التنفيذ عند التحقق.

أخفق اختبار منع التبديل عند تغير جيل المتحكم في القراءة الأخيرة. يُعاد الآن التحقق بعد القراءة، وتبقى الاستعادة معزولة إذا فشلت أو وقع استثناء. اجتازت خمس حالات فقد صلاحية أو استثناء عند خمس قراءات اختبارات ASan وUBSan. نجح 19 اختبار تجهيز وتغيرت بصمة واحدة من 33. [الدليل](../evidence/2026-12-22-controller-readback.json). لم تُفعّل المنافذ أو الكتابات في اللعبة.

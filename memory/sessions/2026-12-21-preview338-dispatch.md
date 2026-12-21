## 2026-12-21 — [بناء 338](https://github.com/alwansan/BO/actions/runs/50866218514)

تطابق الرأس المحلي والبعيد fb6fd19a9ccd084ac95d84059baacb066004af6a. أكدت سجلات التشغيل المباشرة نجاح [UDP](https://github.com/alwansan/BO/actions/runs/50865434513) و[المصدر](https://github.com/alwansan/BO/actions/runs/50865434395) و[فتح الموارد](https://github.com/alwansan/BO/actions/runs/50865434423) و[ARM64](https://github.com/alwansan/BO/actions/runs/50865434573) و[وحدات Android](https://github.com/alwansan/BO/actions/runs/50865434476) و[اختبار المحرك الاصطناعي](https://github.com/alwansan/BO/actions/runs/50865434422).

تطابقت [البصمات المحلية](../evidence/2026-12-21-preview338-preflight.json) 22/22. أُعيدت قراءة [سجل 304](https://github.com/alwansan/BO/actions/runs/50614336938/job/156177589449): measured/draw وboot_taper_motion وhorizontal_shift_stable_background صحيحان. قبل الإطلاق لم يكن حجز سابق، وآخر بناء 337. سُجل الحجز ثم أُطلق 338 مرة واحدة وحُدّثت متابعة التطوير. بدأت [مهمة الفحص](https://github.com/alwansan/BO/actions/runs/50866218514/job/157000886722). لم تتوفر بصمات المرشح أو نتيجة اللعب وقت التوثيق.

بعد التحقق من الحزمة وسجل المرشح وقياس 304، افحص في الزوج memory_before_start وmemory_after_blocked_wait عند تعذر الحركة وoverrun_seconds عند تجاوز مهلة الفتح. إذا بدأت الحركة افحص guest-world-repeat-expiry مع عدادات العرض وصور نهايتي الحركتين. لا تستبدلها بصور الاستقرار.

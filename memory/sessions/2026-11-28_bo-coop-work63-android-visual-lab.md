# Work63 — محاكي Android مرئي بإذن المالك

- توجيه المالك: استعمل CP visual QA مرجعًا، أدخل ISO إلى المحاكي واجمع screenshots/video/logs، ثم محاكيين إن أمكن، واحتفظ بالأدوات والقرارات في المشروع.
- أضيف workflow manual وأداة runner واختبارات محلية. source parts تُقرأ من المسار الذي حدده المالك مع manifest hash/XBE pin. APK preview المعروف baseline فقط؛ لا تفعيل Work62 افتراضيًا أو ادعاء عالم مشترك.
- نجحت3 unit tests (PNG boundaries/UI selector/foreign package refusal) وYAML/bash syntax وفحص سياسة artifact المشفر. مراجعة CP run46155351614 أكدت success وcommit7ddbcf…، وBO smoke45829168176 نجح سابقًا لـJNI ARM64 فقط.
- يلزم تجهيز secret CMS داخل GitHub Actions، ثم dispatch للمختبر؛ لم تصل نتائج emulator بعد. تُحفظ الصور/الفيديو والسجلات الخام مشفرة، ولا ISO/APK plaintext artifact.
- Work62 لم يُهمل: اختبار ABORT للمحول المدمج الأخير انتهى timeout124/minimum_frames7080 قبل أي markers، وpost-readback لم يُشغّل بسبب توقف السلسلة. النجاح المطابق السابق لا يعني نجاح هذا الزوج؛ يُستأنف بعد فحص بيئة Android البصرية.
- التالي تشغيل baseline على محاكي واحد، تنزيل ciphertext وفك الصور محليًا لتحليل import/graphics/crash، ثم تصميم اتصال محاكيين من الدليل لا التخمين. لا طلب هاتف جديد الآن.

- رُفع المصدر `b949313`، وsecret CMS أُعد عبرstdin دون طباعة المفتاح. أول workflow_dispatch أعاد404 لأن الـworkflow غير مسجل على default branch. لم يُعدل main؛ أضيف push bootstrap ضيق لملف workflow فقط على experiment/black-coop، مع fallback APK run/hash مثبتين عند غياب inputs. لا emulator نتيجة بعد.

- بدأ [run46163536547](https://github.com/alwansan/BO/actions/runs/46163536547) على `fa10348`، آخر حالة in_progress. تحقق manifest metadata39parts/1793179648B/SHA256 `f6d15ff277eb19ef4fb9092e245599c7ae68f5a49c6ac7db60934a32ec246c62`؛ restore runner مطلوب ليحسم التطابق الفعلي. background gh-run-watch سيحمّل artifact عند اكتماله ويفك archive إلى مجلد خاص في `/tmp/opencode/bo-emulator-visual-46163536547-*/private` إن وُجد. لا تكرر polling؛ انتظر completion ثم اقرأ الصور عبر read tool وحلل raw logs محليًا فقط.

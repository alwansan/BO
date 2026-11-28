# Work60 — جسر صلاحية الحدث عبر JNI حقيقي

- أضيف `OriginalHostObjectAuthorityCurrent` إلى شاهد الضيف الموجود، يمرر نطاق المشهد الأصلي وتسلسل الحدث إلى `coopOriginalHostObjectScopeCurrent` بالتوقيع `([II)Z`، ويرفض غياب الواجهة أو فشل JNI. إطار JNI محلي محدود؛ الاستثناء الجديد يُمسح والنتيجة رفض، ولا مرجع Java يبقى بعد العودة. لا يُستدعى تحت قفل نشر الوحدة.
- قارئ `ObserveOriginalGuestPendingPart` في حد الإطار يستعمل هذا الفحص قبل معاينة الجزء المؤلف. الرفض يصدر `ORIGINAL_GUEST_PART_AUTHORITY_CHECK_REJECTED` مرة لكل إطلاق. لا يستدعي هذا المسار كاتب ضرر أو يستهلك حدث الطابور.
- `NativeObjectAuthorityHarness` ينشئ Host وGuest عبر TLS حقيقي وRoomSession الفعليين. إشارات المشهد وقيم الجزء اصطناعية. Java يستدعي مكتبة C++، وهي تستخدم دالة JNI الإنتاجية وتطبق عقد طابور الجزء على مخزن اختبار، لا على اللعبة:
  - `mode=0`: تطبيق مرة واحدة والتحقق ثم إخراج الحدث من الطابور.
  - `mode=1`: ABORT قبل التطبيق؛ رفض، صفر كتابات.
  - `mode=2`: ABORT أثناء الكاتب الاصطناعي؛ عزل وكتابة واحدة، ولا إعادة.
- نجحت الحالات الثلاث مع `-Xcheck:jni` بلا تحذيرات؛ اختُبر أيضًا تسلسل غير مسلّم، رمز تذكرة مختلف، واستثناء Java يفشل مغلقًا. أداة `coop/run_original_object_authority_jni.py` قابلة للإعادة داخل CI ولا تحتاج ملفات لعبة، وأضيفت إلى preflight.
- محاولة تشغيل JVM من executable محلي انتهت بمشكلة tagged-pointer في مضيف Android. استُبدلت باتجاه Java → JNI الصحيح للتطبيق. مكتبة الاختبار المحلية تحتاج مسارًا داخل namespace مضيف Termux؛ لا تغييرات في إعدادات أمان الجهاز. Linux CI يستعمل المسار المؤقت المعتاد.
- أمر محلي: `python3 coop/run_original_object_authority_jni.py --output <new-private-dir> --cxx clang++ --native-library-dir /data/data/com.termux/files/usr/tmp`. في Linux احذف الوسيط الأخير. نجح أيضًا تجهيز المصدر وتجميع وحدات Android السبع.
- **حد الدليل:** لا APK جديد، ولا Activity لعبة حقيقية، ولا كاتب ضيف مفعل. اختبار محرك Work58 منفصل عن JNI/TLS هذا. التالي جمع التحققين في محول تطبيق أصلي محدود، وإثبات العمر والإلغاء/المنافسة قبل التفعيل أو طلب تجربة هاتف جديدة.
- أُعيدت الحالات الثلاث بعد إضافة رفض الواجهة المفقودة وغياب JNI، ونجحت دون تحذيرات. نجح بعدها تجهيز المصدر الستة ووحدات Android السبع. المصدر `05cdcd4` قيد فحص [JNI/source preflight](https://github.com/alwansan/BO/actions/runs/46152037974) و[Android platform](https://github.com/alwansan/BO/actions/runs/46152037931)؛ لا تُسجل نتيجة CI ناجحة قبل اكتمالها.

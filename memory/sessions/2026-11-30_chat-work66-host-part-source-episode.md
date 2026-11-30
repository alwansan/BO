# Chat Work66 — ربط حلقة المصدر قبل تحطيم الجزء الأصلي، 2026-11-30

الأساس `65ed93fb7ed1d3d285342fad20d11a55df18f692` مطابق للرأس الحي؛ لا checkout محلي في /mnt/data أو /tmp/opencode، git ls-remote فشل DNS. تعديلات مباشرة على blobs المثبتة؛ CI السابق: الدفعة السابقة على 2fd2f7b3b76fbde2e42db5e82cf6df2bb544c5fe: 46459145715/46459145809/46459145452/46459145461/46459145608/46459145721 كلها completed success. preflight job141990255342 سجّل REAL_JNI_TLS_PART_AUTHORITY_PASS mode=0..8 وREAL_JNI_TLS_INDEPENDENT_FIXTURE_PRESTATE_PASS وREAL_JNI_TLS_AUTHORITY_ALL_PASS.

## الفجوة المصدرية
ObserveOriginalPropDamageBefore يقبل فقط مساري النداء الأصليين المراجعين Work47، ويفصل هوية الصف المؤلف وعمر النشر. OfferOriginalPropDepletionToHostRoom سابقاً قرأ الحلقة الحالية بعد الضرر فقط، فلم يكن لديه stamp للحلقة قبل النداء؛ ثبات world/level/stage وpublication generation وحده لا يكفي لإثبات أنها الحلقة الأصلية نفسها. هذا عيب source guard محتمل لا علة مثبتة للـtimeout أو دليل أن ABA حدث فعلياً.

أضيف OriginalHostPropSourceScope وBuildOriginalHostPartDepletionPayload إلى post-frame contract. اللفافة تقرأ ActiveEpisode قبل تحديد الجزء، ثم تقبل stamp قبل original call فقط إذا كانت شهادة المشهد الحالية صالحة ومطابقة والعمر نفسه. أثناء الإرسال تبني حمولة قيمة host من before/after مثبتة والـstable authored key، وتتحقق من scope الحالية والتطابق وعمر النشر. تظل صلاحية التذكرة والهوست في Java كما هي، مع إعادة فحص original scene/generation قبل JNI. لا guest prestate مصدر للحمولة، ولا pointer على السلك. لا توجد دعوى أن هذا يضمن عدم teardown غير مرصود أو تثبيت التذكرة طوال النداء؛ مطلوب إثبات أصل مستقل. لا تغيير لاستدعاء original مرة واحدة أو تشخيص depletion المحلي 2138، ولا guest writer أو readiness أو wire أو freshness.

## Regression
داخل test_room_original_post_frame_contract.cpp نفسه، ذاكرة مؤلفة اصطناعية: prestate المصدر وdepletion الحقيقيان في نموذج الذاكرة، payload يطابق key وhealth/definition/part قبل الكتابة، رفض scope مختلفة بما فيها episode جديدة عند نفس العنوان/المرحلة، غياب source قبل النداء، عدم depletion، key غير صالح، generation صفر، وعمر معاد نشره مع readback قديم محفوظ. لا تغيير للقيمة عند الرفض. marker ORIGINAL_HOST_PROP_SOURCE_SCOPE_PASS مطلوب من preflight C++ ASan/UBSan، وتجميع Android source units؛ CI pending. لا اختبار محلي جديد أو أصل مأذون هنا.

التالي: أغلق CI، ثم source مستقل فعلي على host مرتبط بشهادة الحلقة وعمر الوحدة، مع consumer مستقل على guest؛ لا تستخدم PrivatePartAuthorityFixture.prepare التاريخي كدليل. تابع P2 attribution/retirement وordinal/lifetime/paired V2. لا phone microtest، لا تعديل 350ms/30 samples/TTL أو AI/أصول/حفظ/POV، لا owner-asset workflows. BLACK الثنائي46247006864 ما زال غرفة/Start/resources فقط.

## متابعة CI
رأس المصدر `83cbcd0240f78ab842df6bc843090069abc9bff9`. [46461769298](https://github.com/alwansan/BO/actions/runs/46461769298) BO-COOP room network game bridge source preflight: in_progress؛ [46461769196](https://github.com/alwansan/BO/actions/runs/46461769196) BO Android complete source units without game assets: in_progress؛ [46461769252](https://github.com/alwansan/BO/actions/runs/46461769252) BO-COOP parallel original engine tracks (source only): in_progress؛ [46461769576](https://github.com/alwansan/BO/actions/runs/46461769576) BLACK Co-op isolated UDP probe: completed success. تحقق marker الجديد قبل قبول الاختبار. لا owner-asset workflow ضمن هذه التشغيلات.

## إغلاق CI
CI السابق على 83cbcd0240f78ab842df6bc843090069abc9bff9: 46461769298/46461769196/46461769252/46461769576 كلها completed success؛ job141999629147 سجّل ORIGINAL_HOST_PROP_SOURCE_SCOPE_PASS وREAL_JNI_TLS_INDEPENDENT_FIXTURE_PRESTATE_PASS؛ job141999633810 جمع وحدات Android السبعة بنجاح في الوضعين. لا ربط/تشغيل لعبة.

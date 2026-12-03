# تسليم Chat بعد Work66 — حدود عمر المشهد — 2026-11-30

الأساس `199499f5abdf702c724d351585202b743e786e92`، الكود `2c93f68c77b1983919dc5934e306434b1f6fcf2d`، رأس التوثيق الحي عبر GitHub. تطابقت ملفات الدفعة السابقة المحلية ببصمات Git؛ تعذر clone DNS. لا حذف للعمل القديم. CI السابق 46344679302 و46344679357 و46344679380 و46344679375 completed success.

[التصميم والأوامر](../../docs/ORIGINAL_SCENE_LIFETIME_CHAT_AR.md)، [الدليل](../evidence/CHAT_WORK66_SCENE_LIFETIME_2026-11-30.json).
- رصد lifecycle shadow عبر launch/stream/unload على الخيوط المختلفة، وإثبات endpoint exact backing عبر SDK فقط. اختبار C++ synthetic تحت ASan/UBSan ناجح؛ LSan معطل. ليس برهاناً لordinal أو عمر كائن المشهد أو وصول unload الفعلي. لا تغيير ready/350ms/30 samples/network freshness.
- أصلح fixture المختبرين اللذين فشلا في46270458120 بسبب /tmp/opencode. فصل workflow harness التلقائي source-only عن original-engine manual-only. لم يُشغَّل المحرك الخاص، لم يُبْنَ APK. حافظ على allowlist وإثباتات الأصول.
- CI لهذه الدفعة ينتظر الفحص الحي. بعد النجاح تحقق من link/reachability وقياس الطرفين المأذون؛ أثبت كامل lifecycle وoriginal frame ordinal قبل تفعيل العقد.
- Work66: room/Start/resource acceptance فقط؛ لا READY/COMMIT ولا shared gameplay. P2 وguest apply الحقيقيان ما زالا ضمن الخطة. لا تجربة هاتف جزئية.


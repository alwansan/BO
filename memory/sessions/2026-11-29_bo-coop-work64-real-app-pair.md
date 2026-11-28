# Work64 — تطبيقان حقيقيان وربط صريح بين محاكيين

## الهدف

بعد إثبات المرحلة الأصلية بصريًا في46190153744، طلب المالك مواصلة المنتج الرئيسي: بشر مرئيون في عالم واحد وإكمال القصة. لا تكفي إضافة مختبر أو نجاحTLS؛ يحافظ هذا العمل على فصل الأدلة.

## التنفيذ

- `boot_guest.sh` ينشئAVDثانيًا/API35علىemulator-5556 بذاكرة2GiB ومعالجين وpartition8GiB، بلاroot أوتغييرSELinux.
- `pair_network.py`: guestlocalhost24872→adb reverse→runnerlocalhost24873→adb forward→hostemulator24872. لا افتراضbroadcastبينNATs. serialانمختلفانemulator-only، no-rebind، cleanupللقاعدتين المحددتين.
- `dual_runner.py` يجهز التطبيقين الحقيقيين بالتوازي وبـSAF نفسه؛ `--stop-at-menu` يمنع انتظار4دقائق ثمattractmovie قبل فتح الغرفة. OCRينقرCOOPثمHOST/JOINROOM فقط ضمنnativeappبلاحوار. HOST/JOINعبرالواجهةالأصلية، manualaddressثابت127.0.0.1لتجربةADBالمعزولة. يتطلبJOINEDوعرض2/4علىالمضيفقبلSTARTمفعّل. يلتقطحالةالطرفينبعدStart، لايفترضloadedأوsharedworld.
- workflowيدعم`lab_mode=dual`اختياريًا؛ baselineيبقىافتراضيًا. كلاالمسارينrawمشفرانفقط. لم يُعدَّلAPKاللعبةأوISOأوالحفظ.
-27اختبارPythonنجحت، shellsyntaxلكلاالسكربتين وpy_compile وdiffcheckنجحت. runtimeالتطبيقينلميثبتبعدالدفع/dispatch.

## المراجعة الأصلية الموازية

مراجعةread-onlyمنوكيلexploreحددتproductionP2مايزالpassiveفي`room_original_post_frame_witness.hpp:380–435` وpadactivationfalse/falseفيprepare. المساعداتOriginalSetupKernelIO/OriginalHumanUpdateTickموجودةلكنليستscene-ownedproviderمنتجًا.

أحدثaudioevidenceWork53: زنادP2تعطل001416D0، entriesفارغة؛ 001480F0→001417B0تحميل/نشر، entriesتوجدخارج0x290row/backingوملكيتهاوتوقيتنشرهاغيرمحسومين. تجاهلالقراءةالفارغةنقلالفشلإلى000BC860وليسإصلاحًا. التاليأدلةنشرoriginalaudioوالملكيةقبلتفعيلprovider؛ لاskipللأصواتأوAIتعديللإظهارنجاحزائف.

## القيود والخطوة التالية

46199689807/17e8700فشلbootstrapguest:hostmenu/imagePASS،guestRecentresetاستُنفدوالجذرفارغ. logsROOT/DOCUMENTترىISO،لاCHILD؛RefreshTaskNPE:nameفيacquireUnstableContentProviderClient. أضيفpicker_reset.pyيمسححالةمنتقيDocumentsUIالمثبتفقطقبلappstart، داخلqemu/serialguard، لاgame/provider/saves.33visualtestsPASS(قصرالمسحعلىpickerورفضphysicaldevice). runtimeقبولمعلق؛ لاroom/Start.

46198821447/cf606a2:guestimage/menuPASS،hostParseErrorلأن01launch.xmlهوcatNoSuchFile. أضيفui_capture.pyfreshdump4محاولاتوملفخاصبكلcapture/attemptمعrmقبلdumpوقبولhierarchyفقط؛ يرفضالنصالفاسدوXMLغيرhierarchy، لارفعجاهزيةمنretry.31visualtestsPASS. التاليruntimeللإصلاحثمroomdensity120/HOST/JOIN/Start؛ لاsharedgameplay.

46197627233/b6f33b1فشلguestقبلlaunchrequested:copyverifiedtrue،amstart-WعادغيرصفرمعStartingIntentفقط،crashbufferفارغ. density120لمتصلإليهاالتجربة. إزالة-Wمنlaunchالرئيسيخطوةلتجنبlaunchwaitالداخلية؛ السببغيرمثبتولايجوزاعتبارهاrepairruntimeمؤكد. تظلnativeimage/menu/screensشروطالقبول. التاليdualretryواحدوتحليلنتيجته.

46196707806اكتمل:bothimagesopened/forwardingtrue،RoomJoined/Startfalse. HostoverlayXMLفي06hostcreateيثبتIDLEواسمالغرفةلكنزرhoststartغيرظاهر؛ density210على540pxيقصform. أضيفdensity120للـroomphaseمعframebufferنفسه؛ runtimeمعلق. guestpickerاجتاز، فلاكررإصلاحهأوادّعِاتصالًا.

متابعة1fc4ed9:29visualtestsPASS. لم يوجدrunنشط عندالتحقق؛dispatch204وبدأ46196707806لتجربةRecentrootresetثمHOST/JOIN/Start. collectorجارٍ، النتيجةمعلقة. هذااختبارpreviewAPKنفسهوليسمنتجco-opمكتمل؛ يجبفصلنجاحالغرفةعنالأجساموالتحكمالمستقلوالتفاعلوالقصة.

بدأ46195329311على882ebc3بعد28visual+3soundtests وdiffcheck وdispatch204؛ collectorجارٍ. querytraceنتيجتهمعلقة.

46194147355على200cc0f: hostbootstrapPASS/nativeimage/menu/appalive، guestpickeremptyroot/runtimeerror. liveROOT_QUERYوDOCUMENT_QUERYيريانfiletrue/1793179648؛ finalrun-asيؤكدنفسالملف. لاCHILD_QUERYمرصود. راجعتAOSPAndroid15DocumentsProvider:BundleoverloadيفوضإلىStringsortoverload؛ أضيفentrylogعندكلاالمسارين وDOCUMENT_RETURNrowsللتفريقبينتعثرrootmetadataوقبلchildcall. streamيحتفظearlywarningsمشفرًاأيضًا. لاguestpermissionsتغييرولاشaredworldادعاء، roomلمتُختبر.

بدأ46194147355على200cc0fبعد28visualtests+3soundauditTestsناجحة، معBLACKlivestreamلمنعفقدimageopenevidence. collectorجارٍإلى `/tmp/opencode/bo-dual-emulator-46194147355-*/evidence/private`. لاroom/Startنتيجةبعد.

نتيجة46193095748على82f1e62: كلاbootstrapتقاريرهماmenuOCRtrue/appalive، guestnativeimage=true، لكنhostfinalringلميبقَفيهGame:imageفرفضbaselineبـBaselineNotReady. راجعتhoststartup15فهيmenuchromeأصليةأثناءanimation، لاgameplayأوconnectivity. room/Startلميختبرا. أضيفBLACK:Iإلىfilteredlivestreamالحالي(بعدlogcatclearوقبلappstart)، والـnativeimagegateيفحصfinalringأوالstreamالمحفوظلـrunنفسه. regressionيثبتفقدmarkerمنfinalمعوجودهفيlive، ويرفضغيابهمامنالاثنين. لااستبدالالشرطبمجردmenuOCR.

بدأ [46193095748](https://github.com/alwansan/BO/actions/runs/46193095748) على82f1e62بوضعdualعبرpushالمحدودلـworkflow.27اختبارًاوفحصshell/YAML/pycompileنجحت؛ collectorجارٍإلى `/tmp/opencode/bo-dual-emulator-46193095748-*/evidence/private`. لاruntimeنتيجةبعد. مراجعةread-onlyموازيةتتبعsourceأدواتaudioالأصليةفيالمختبرالخاصلتحديدpublicationprerequisite، دوننشرgeneratedgamecode.

زوجالمحاكياتيفحصAPKpreviewالقديم، فلايُثبتWork62أوممثلP2الجديد. اقرأدليلroom/StartالحقيقيثمحددعائقActivity/nativechronology. بالتوازيأكملالصوت/موفرP2قبلتفعيلpadgates، ثمsharedparts/NPC/objectivesوبكسلاتالأجسام. لاAPKقبولأوطلبهاتفجزئي.

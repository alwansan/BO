# Work63 — محاكي Android مرئي بإذن المالك

## أول تشغيل فعلي ومراجعة الصور

**تحقق2026-11-29 — 46190153744/f866640أولoriginalAndroidlevelvisualbaseline:** راجعت03runtime07وفيهاداخلالمبنىالأصلي/pistol/health/ammoوتحكمtouch. اختياربدءالمهمة/Normalواستعراضالقصةتخطياinputعادي. logBO_STAGE_RESOURCE_OPEN_LEVEL_00_TYPE_0/1، HOOK001endedrecords464/readfailures0، FatalSignal0. JSONprobe466records=1start+160player+180pool+113animation+11LOD+1end؛ 464observationsبالضبط. لايرتقيresourceopenوحدهإلىsceneproof؛ الصورةوالعيناتدليلمنفصل. APKpreview46093543219نفسه، ليسadapterWork62الجديد. لاindependentmovement/networkroom/محاكيين/sharedworld. evidenceallowlistedفيWORK63_ANDROID_FIRST_LEVEL_VISUAL_2026-11-29.json؛ rawgamepixels/probesظلتمشفرة. التاليsource-checkedinputsmokeثمtwo-emulatornetworkexplicitforwarding/Startchronology، دونطلبphonepartialtest.

بدأ46190153744علىf866640بعد24tests وdiffcheck وdispatch204؛ collectorجارٍ. missionintroskipنتيجتهمعلقة.

46189074974على167de97نجحbaselineوالأتمتة: originalmenu/firstmission/Normalpressedtrue، mission-setupصورتان. راجعت03runtime07: cinematicلقصةبعدNormalبترجمةعربيةوزرpause، FatalSignal0بفحصlogcat؛ لاresourcelevel/مرحلةموثقةبهذاالفحصولامشهدلعب. أضيفloopمستقلبعدNormal12polls×3s، pauseglyphشرطكلskip وwait5/retry3/2skipsحدًا؛ لاتيتر/missionselectionعشوائيولاreload/gamewrites. التاليFPV/loaderlogبعدskip، لاsharedworld.

بدأ46189074974على167de97بعد24tests وdiffcheck وdispatch204؛ collectorجارٍ. titleretryruntimeنتيجتهمعلقة.

46187981560على3cd6287نجحbaselineلكنactionsintro/titleفقط؛ راجعتstartup23creditلاmainmenu، فلميختبرانتظارlabelsأوdifficulty. أضيفretrytitleواحد>=3sإذاclassifierلايزالtitle، لاretryفيmenu/modal؛ حد2title+4skips6inputs، ويظللـ24pollsسقف. أضيفstartup_action_observationsframe/time/classificationفيsummaryبلاقيمخاصة. السببالمحددلملاحظةtitleبعدinputلميثبت؛ لاادعاءinputأصلححتىالصورة.

بدأ46187981560على3cd6287بعد23tests وdiffcheck وdispatch204؛ collectorجارٍ. menuanimationwaitruntimeنتيجتهمعلقة.

46186936229علىd4e81eabaseline/menuOCRنجحلكنfirstmissionpressedغائب؛ راجعتstartup14وفيهmenuchrome/DRAG/TAPقبلظهورlabelالعناصر. policydoneعندmenuكانصحيحًالوقفskip، لكنrunnerأنهىمراقبةfirstmissionقبلphrase. أضيفانتظارmenu+safe+missingexacttargetبلاinputحتى24pollsمحدودة؛ لاخفضثقةlabelأونقرإحداثياتمتوقعة. Normaldifficultyلميختبربهذهالمحاولة.

بدأ46186936229علىd4e81eaبعد23tests وdiffcheck وdispatch204؛ collectorجارٍ. Normaldifficultyselectionruntimeمعلق.

46185917507على59aa1eeworkflowنجح، startupactions(title,skip,skip)، originalmenuobserved وfirstmissionpressedtrue. راجعت03runtime07: شاشةاختيارمستوىالصعوبةالأصليةبالعربيةمععاديمحدد، سهل/صعبمرئيان. لامرحلةبعد. أضيفnormal_difficulty_targetيشترطاختيار/مستوى/الصعوبة/عاديكلهابـOCR>=50وواحدعادي؛ 6polls×3sمعOCRsinglethreadوmodal/packageguard، press400مرةفقط. اختباراترفضheadingwrong/duplicate. التاليloading/missionselectionإنظهر، دونgamewritesأوfakeREADY.

بدأ46185917507على59aa1eeبعد22tests وdiffcheck وdispatch204؛ collectorجارٍ. phasebudgetruntimeنتيجتهمعلقة.

46184967282على741c95bنجحSAF/native/appalive؛ actionsاثنانintroقبلtitleثمpolicyتوقف. راجعت03runtime07فهوtitlecredit، لاmenu. أضيفphasebudget:preintro2ثميراقبtitleبلاclick، titleمرةتعيدpostbudget2، totalskips4كحدأقصى؛ لاinputloopمفتوحولاgamewrites. regression0/5/8pre،title20،post25/30/33ثمstop36. rootemptyلميحدثهذهالمرةفلايُدّعىتفسيرهالنهائي.

بدأ46184967282على741c95bبعد21tests وdiffcheck وdispatch204؛ collectorجارٍ. earlyproviderlogالتشخيصيمعلق.

46184003861على6e9e651فشلقبلnativeopen/التخطي: emptyroot/recoveryexhausted. XML02import03يثبتdrawerrowandroid:id/titleموجودومحددصحيحًا، 04عادللrootفارغ؛ ليسنفسbreadcrumbbugالقديم. لاCHILD_QUERYفيfinalringبعدانتظارطويل؛ لايثبتغياباستعلاممبكر. أضيفadbfilteredlogcatBoFixturestreamمنقبلappstartإلىprivateprovider-live-log، ينتهيfinally، وROOT_QUERY/DOCUMENT_QUERYpresence/sizeبلاpath/userdata. التاليالتحقيقفيprovider/filevisibilityعلىAPI35؛ لاتعدّلskipمجددًاحتىيُختبر.

بدأ46184003861على6e9e651بعد21tests وdiffcheck وdispatch204؛ collectorجارٍ. statefixruntimeنتيجتهمعلقة.

46183073784علىe6bd235baselineنجح؛ actionintro_skipمرةثمstartup03titleبلاcreditبعد، TSVmenu=falseفليسfalse-menuclassification. Policyانتهىبمهلة15sالتيتشملOCR/uiautomatorlatency. أضيفtitle_pressedمستقل: عندظهورtitleلاحقًابعدintroيرسلtitleمرةويعيدانتظارintroالحقيقي؛ مهلةstate120sبدل15sمعloop16واحدtitle/اثنينskipsكحدأقصى. regressionintro0→skip20→title35→intro40→skip45. لاgameplayأومهمةمثبتة.

بدأ46183073784علىe6bd235بعد20tests وdiffcheck؛ collectorجارٍ. dependencyfix/runtimeنتيجتهمعلقة.

46182520456على272eeaa: nativeimageنجحلكنstartup00/TSVثمFileNotFoundError؛ ffmpegالذيأضيفللـglyphلميثبتفيworkflowapt(كانمحليًامتاحًا). أضيفffmpegمعversioncheckقبلownerinputs، وOSErrorفيOCR/cinematicclassificationيمنعالنقرغيرالمصنفويواصلruntimeobservation. لااستنتاجعناللعبةمنfixturedependency، ولاintro/menuselectionاختُبرهذهالمرة.

بدأ46182520456على272eeaaبعد20tests وdiffcheck وdispatch204؛ collectorجارٍ. introoverlaydetectionruntimeنتيجتهمعلقة.

46181361897على2b02462baselineنجحلكنstartupactions0، لامهمةmenuاختيرت. راجعتstartup15و03runtime07: videointroوزرpauseأعلى. titleلميمرفينا‌فذةOCR، فكانمنعالinputصحيحًاحسبpolicyالقديمةلكنغيرمكتملللتوجيه. أضيفcinematic_overlayيستخرج24x24grayscaleمنموضعpauseالمرئيبـffmpegويشترطعمودينمضيئينوفجوةوحوافأغمق؛ لاgameassetأوصورةtemplateمحفوظةبالمصدر. معايرةالخاصةintrotrue/titlefalse، testsflat/malformedرفض. StartupPolicyيسمحintroمباشرًابلاtitleويبدأ5sعندأولرصدpauseثمretry3smax2، ولاينقرفيloadingبلاحالةintro.20testsنجحت. runtimeالتاليغيرمثبت.

بدأ46181361897على2b02462بعد18tests وdiffcheck؛ collectorجارٍ. mainmenuskipمثبتبالسابق، firstmissionselectionنتيجتهامعلقة.

**46180349311على2218ddeيثبتالتخطيإلىقائمةالأصل:** startup05title،08mainmenuبالعربيةمعبدءالمهمة/الإعدادات/COOP/خروج، imageمراجعةوscreen_flagsmenu=trueفتوقفpolicyعندها. final03runtime07introسلاحمعpauseبعدidle، لايُلغيبلوغالقائمةولايثبتمهمة. إضافة--open-first-missionoptinيضغطphraseبدء+المهمةفقطبنفسblock/par/lineوثقة>=50؛ actualOCR91/88وبوكسمنتصف520,178على960x540. unitيرفضالإعداداتواختلافسطرالكلمتين. لاchoosedifficultyعشوائيولاREADYأوgamewrites.

بدأ46180349311على2218ddeبعد17tests وdiffcheck وdispatch204؛ collectorجارٍ. sustainedtouchفرضيةاختبارلاruntimeنتيجةبعد.

46179265906علىf756748نجحbaselineوتعرّفcreditوأرسلtitle_tap+2intro_skip_attempt، لكنرا‌جعت03runtime07وبقيعنوانالتعريب. لاmenu/skipproof. مصدرnative/touch.cppFingerDownيدخلCursorفيmenusويعتمدالأحداث، فلايُفترضضمانالتقاطtapعلىترجمةبطيئة. التغييرالتاليstationaryswipe400msنفسالإحداثياتليتجاوزframesبطيئة؛ لايُدّعىأنسببالفشلثبتمعدلframes. max3actionsوتوقفmenu/modalكماهما.

بدأ46179265906علىf756748بعد17tests وdiffcheck وdispatch204. معايرةعلىTSVالخاصةمن46178222627:01false،07/08/10trueللـtitle؛ لاأصولأوOCRrawنُشرت. collectorجارٍ، runtimeالتخطيمازالغيرمثبت.

46178222627على60c682aworkflowنجح/appalive/nativeimage، startup00..15TSVاكتملتولامؤشرOCRtimeout، لكنactions0. فحصTSV: logoمشوهOCR، بينما07..13محمد/عدنان/ELECTRONIC/ARTSكلهابثقة91..96. أضيفconjunctionللأربعكلمات>=85كبديلtitleحسبالمالك؛ لااعتمادالمعربالمخطوءOCRأواسممنفرد. unitيرفضغيابكلمةأوثقةضعيفة. لاruntimeinput/skipمُثبتفيالتشغيلالسابق.

بدأ46178222627على60c682aبعد16tests وdiffcheck وdispatch204؛ collectorجارٍ. OCRsinglethread/failclosedدليلruntimeمعلق.

46177535588على4ca1a6bفشلTimeoutExpiredبعدnativeimageوالاستيراد؛ 12صورحتىstartup03. أعيدتنزيلartifactبعدتعثرdownloadالأولبنجاح. startup00..02XML/TSVحاضرة، startup03XMLحاضروTSVغائب؛ OCRهوtimeoutالمحدد. نواتجOCRجزئيةلاتقرأBLACKبدقة(مرةLACK)، ولاstartupactions؛ لاتوسّعacceptanceبتخمينحروفمنفردة. أضيفOMP_THREAD_LIMIT1ومهلة15s، timeout/CalledProcessErrorيعلّمstartup_ocr_incompleteويوقفالنقرلاالمراقبة. الدليل `/tmp/opencode/bo-emulator-visual-46177535588-retry-ry9l0san/evidence/private`. لامهمةأوتخطيstartupمثبت.

بدأ46177535588على4ca1a6bبعد16tests وdiffcheck وdispatch204؛ collectorجارٍ. sourceselectorالدقيقمرفوع، runtimeنتيجتهلمتصدر.

46176451820على10472bbفشلقبلsmartstartup/nativeopen؛ startup00داخلpickerتوقفبأمان. راجعت03runtime07rootفارغ، finalrun-aslsيثبتISO1793179648byteبـappdatafile/fixtureUID. لاCHILD_QUERYفيlogالمتبقي؛ لايثبتعدمحدوثهقبلrotationbuffer. XMLيثبتBLACKLabISOعلىbreadcrumb_textوعنوانtoolbarبلاresourceID، فالgenerictextselectorيعيدالنقرعليهما. أضيفprovider_drawer_targetيشترط:id/titleوpackagepicker، regressionيمنعbreadcrumb/toolbar. Showrootsمحدودمرتين(الاختيارالأول+reopenواحد)؛ لاloopغيرمحدود. سببrootالفارغالابتدائيلميفسربشكلقاطع، لكنstallselectorمؤكدمنXML.

وصلتنتيجة46175867057/a7e0b21بعدبدءsmartstartup: workflow/Saf/nativeopen/appaliveنجحت، screenshots960x540وفيديوlate60.438189sموجود، FatalSignal0بفحصlogcat. راجعت03runtime07فتظهرBLACKوسطرالتعريبتمامًامثلنقطةتوجيهالمالك. هذهلاتختبر10472bb؛ لاخلطبينالرأسينولاتكرارdispatch. النتيجةالمعلقة46176451820تبقىالمحاولةالحالية.

بدأ46176451820على10472bbبعد15tests وdiffcheck؛ collectorجارٍ. أولruntimeلـsmartstartupمعلق. محفوظتوجيهالمالكوفيديوهفيملفاتالنطاقوالاستعادة؛ لمينشرالفيديوالخاص.

المالك أرسلvideo26.656463s/2400x1080وشرحtitletapثم3–5s/introskiptapوتكرار3s، وreloadداخلstageلتخطيبعضالتعليمات. راجعتcontactsheetكل3s: consentعند0، title3–6، intro9–15، mainmenu18، COOPROOM21–24. ليسفيديوsharedgameplay. أضيفstartup_policy.pyوtests: OCRمحليtesseracteng+araعلىصورالمحاكي، BLACKكبير>=35%عرضثقة60للـtitle، كلماتmenuعربية/COOP/ROOM/TAPتوقف؛ taptitleثم5sثمskipوتكرار3sواحد، حظرmodal/foreignUI، مهلة15sبعدtitle، max2skips. OCRrawيبقىCMSمشفرًا. smartmodeيعطّلENTERالموقتالقديم؛ لارeloadأوmissionselectionعشوائي. runtimeلميثبتبعد؛ run46175867057السابقلايزالcollectorالخاصبهجارٍعندكتابةالتغيير.

بدأ46175867057علىa7e0b21بعد13tests وdiffcheck؛ collectorجارٍ. reduceddisplay/latevideoنتيجتهمالمتصدر، sourceمرفوع.

46174863258على7c95200نجح240s/appalive/nativeopen، ENTERواحدمسجل. راجعت03runtime03رسومعنوانمتحركةو03runtime07صورةداكنةبـpauseoverlay. FatalSignal0، logالفحصلميقدمlevel/missionproof. أضيف--reduced-emulator-displayoptinبحارسemulator-serial/qemuقبلwm540x960/density210لتقليلكلفةSwiftShader؛ لاAPK/gameassetتعديل. تسجيلثانٍ60sيبدأقبلruntime04إضافةللأول. اختباراتومحاولةهذهالتغييراتمطلوبةقبلنتيجة.

بدأ46174863258على7c95200بعد13tests وdiffcheck؛ collectorجارٍ. هذهالمرة240sو8صورلرصدfrontendبعدENTERواحد. لاAndroidنتيجةلذلكبعد.

46174152852على76223b8/API35نجاحثان: SAF/nativeopen/appalive، importOKوcaptureconsentأُغلقا. راجعت03runtime02: عنوانBLACKمعسهامtouchبلاmodal؛ FatalSignal0، لاmission. مصدرpinnednative/touch.cpp151يقولmenusarrowsdpad/Enteraccepts/Backspaceback. أضيف--frontend-confirmاختياري: ENTERعاديواحدبعد90sمنالرصدإذاappXMLحاضروpicker/permission/alertTitleغائب. window240s/8صورلتمييزبطءemulationعنانتظارinput؛ الفيديويبقىأول60s. لاعدادgameplayمنinputأومنworkflow، ولااختيارمهمةعشوائي.

بدأ46174152852على76223b8بعد13tests وdiffcheck وdispatch204. collectorجارٍ؛ إغلاقimportOKومابعدهلميثبتبعد. رسومالعنوانفي46173379103مثبتةبالمراجعة.

**46173379103على15919e0/API35نجحفعليًا:** SAFimport/nativeimage/baselineready/appalive=true، game.isoاختيروأعيدمنDocumentsUI. راجعت03runtime02فتظهررسومBLACKالعربيةالأصليةوشعارالعنوانخلفGameimported/OK، وليستمجردشاشةAndroidأوسواد. CHILD_QUERYfilepresenttrueمرتين، provideropenمرة، nativeimageمرة،FatalSignal0بالفحصالمحدد. السابقrootالفارغغيرمفسرقاطعًا؛ لايُدّعىإصلاحهبتغييرlogging. API35أبقىpreviewAPKنفسهحيًافيهذهالمحاولة، بينماAPI30انهارtranslation؛ ليسضمانتوافقعام.

أضيفإغلاقرسالةGameimportedبالتحقّقمنandroid:id/alertTitle+النص+packageاللعبةثمOK، فيimportloopوruntimewait. regressionيرفضحزمةأخرىوعنوانDeletefiles. التاليالشاشةالتاليةوالمرحلةالأصلية، لاsharedgameplayأومهمةمُثبتةبعد. privateevidence `/tmp/opencode/bo-emulator-visual-46173379103-ohoji_vz/evidence/private`.

بدأ46173379103على15919e0 بعد12tests وdiffcheck وdispatch204؛ collectorجارٍ. تشخيصchild-query/finalfileلمتصدربعد، sourceمرفوع.

46172818803علىc508dab/API35: tutorialdismissنجح، rootBLACKLabISOبلاtileفيالصورة03runtime02، iso_filename_selectedfalse/nativeopenfalse. SHAداخلfixtureقبلlaunchنجح. فحصlogالمحددلميظهرproviderqueryexceptionقاطعًا؛ لااختراعتشخيصMIMEأوصلاحيات. أضيفBoFixtureCHILD_QUERYfile_present/sizeفيprovider، وfinalrun-asls-lZfiles/game.isoفيrawencrypted. التاليتمييزعدموجودfileعندqueryمنfiltering/UI، ثمفقطتوافقARM.

بدأ46172818803علىc508dabبعد12tests وdiffcheck وdispatch204. collectorجارٍ؛ Androidنتيجةإزالةtutorialلمتصدر. المصدرمرفوعexperiment/black-coop.

46172274297على7ab1e24/API35: appحي، abisx86_64/arm64-v8a وlibndk_translation، لكنالصورة03runtime02تظهرsystemViewingfullscreen/GotitفوقChooseISO. XMLيثبتpackageandroid/idimmersive_cling_titleوandroid:id/ok. لميفتحISOولااختبارSIGILLأصلًا. أضيفhelperمحدودللعنوان/id/packageواختباررفضforeign/wrongtitle؛ يضغطالموافقةالمرئيةثميرجعloopالاستيراد. لاgamepermissionsجديدة.

بدأ46172274297على7ab1e24بـAPI35بعد11tests وdiffcheckناجحين؛ collectorجارٍ. لاruntimeنتيجةللصورةالأحدثبعد.

46171647730على13ba475: provider-openثمGame:image1793179648bytes/574files وdefault.xbeSHA1مطابقc5. VulkanSwiftShaderتهيأ؛ timeline/dynamicrenderingfallbacks، ndktranslationunknownvkprocwarnings. انتهىSIGILL4SI_TKILLبـlibndk_translationDecoderDecodeSimdScalarTwoRegMisc→DecodeDataProcessingSimdAndFp→InterpretInsn. لااستنتاجبأنVulkanwarningsسببSIGILL؛ backtraceيثبتtranslationdecoderفقط. API30google_apisx86_64بـARM64bridge؛ تغييرworkflowإلىAPI35لتجربةتوافقحديثةبلاpatchللعبة. nativeimageمقروءلكنbaselinefalseصحيحلأنprocessمات، ولاgamepixels. أضيفsaf_native_image_read_observedلتمييزهذاالإنجازعنstrictsaf_import_verifiedالمشروطببقاءbaseline.

بدأ46171647730على13ba475 بعد11tests وbashsyntax وdispatch204. collectorجارٍ؛ provider/UIAPKمنفصلانلكنAndroidنتيجتهمالميصدربعد. stagingالواسعأدخل4pycacheعرضًا؛ أزيلتمنindexفقطفيb6417e6دونمسحالمحلي وأضيف.gitignoreداخلandroid_visual_lab. لاprivateassetsضمنهذهالملفات؛ تجنّبadddirectoryالواسعلاحقًا.

46171078564على9ce4c6f: focus/down/uptrue، READ_ONLY_DOCUMENT_OPENظهر17:36:27.226؛ بعدنحوثانيةActivityManagerKillinggameبسببdepends-on-provider-in-dying-proc، gameSIGKILL9. راجعتالصورةالنهائيةlauncher. لاFATALJava/nativeفيالفحصالمحدد، ولاnative-image-open. السببfixturelifetime: instrumentationوproviderبنفسpackage؛ انتهاءالاختبارينهيproviderوتقتلAndroidالعميلالمعتمدعليه. أضيفfixture-ui-manifest/packageAPKمستقلبلاprovider؛ instrumentationيستهدفUIنفسهفقط. providerAPKلاinstrumentationبه، والـrunnerيثبتالاثنين. regressionيؤكدpackageمختلفوغيابproviderفيUI. لاSAFimportcompletionأوGPUرسممثبتحتىالتشغيلالتالي.

بدأ46171078564 على9ce4c6f بعد11tests وdiffcheck وdispatch204. collectorجارٍ؛ التغييراتوالتسليماتالسابقةمرفوعةدونforce. Androidنتيجةvirtualkeyboardمعلقة.

46170337921على36b0ad2: FOCUS_VERIFIED=true،KEY_INJECTED=false،ACTION_CLICK=false،provider-open0. إذنfocusنجحورفضinputمحدد؛ لاproofلمشكلةاللعبة. KeyEvent(action,key)القديملايحددsource، أضيفSOURCE_KEYBOARD/KeyCharacterMap.VIRTUAL_KEYBOARD/timestampsمتسقة وdown/upbooleansمنفصلة. markerالقديمgesture-injectedكانمضللًاعندرفضالمفتاح؛ تغيّرإلىactivation-attempted-not-import-proof. collectorنجحفيجمعالدليلالمشفر، workflowفشلشرطpickerبحق.

جامع46170337921الأولانقطعerrorconnectingapi.github.com؛ RESTبعدهrun=in_progressولاfailedstep. أضيفwatch_runيعيدالانتظار3مراتحدًاأقصىويتأكدمنstatus/conclusionبعدwatchexit1، ويفشلقبلdownloadإنلميُؤكداكتمالrun.3regressionsجديدة:transportrejoinنفسrun، terminalfailureبلاretry، unknowncompletionbound.11اختبارًااجتازت. collectorأعيدلنفسrunدونdispatchجديد، الدليلإلى `/tmp/opencode/bo-emulator-visual-46170337921-retry-*/evidence/private`.

بدأ46170337921 على36b0ad2 بعد8tests وdiffcheck وdispatch204. collectorجارٍ؛ كلsourceوالتسليماتالسابقةمرفوعةدونforce. لاAndroidنتيجةبعد.

46169637218 على0e9fa0b: document-input02 يثبتACTION_CLICK=false وtargetid=com.google.android.documentsui:id/item_root وprovider-open0. XMLالسابقitem_rootfocusable=true/clickable=false. أضيفACTION_FOCUSثمrefresh/isFocusedقبلحقنENTER؛ لاkeysإذالميثبتfocus، fallbacktouchفقطعندذلك. لاruntimeللتغييرقبلCI. راجعتAOSPandroid11pickerActionHandler: فتحالمستنديمرمنmodeldocument/configenabledثمonDocumentPicked؛ لا دليلأنالمزوّدفتححتىالآن.

بدأ46169637218 على0e9fa0b بعد8tests وdiffcheck وdispatch204؛ collectorجارٍ. sourceوالتسليماتالسابقةمرفوعة، AndroidنتيجةACTION_CLICKلمتصدر.

46168983764 على41556a7: document-input02 يعيدgesture-injected ولااستثناء، provider-open0. راجعت03-runtime02: tilegame.iso1.79GB داخلBLACKLabISO، لميفتح. intentlogيثبتOPEN_DOCUMENT/CATEGORY_OPENABLE/*/*، فلايُفترضdirectorypicker. إضافةACTION_CLICKمباشرعلىaccessibilitytileتسجلbooleanوtargetIDخصوصيًا، وtouchfallbackفقطإنfalse. لاادعاءأنذلكسينجحقبلCI. الدليل `/tmp/opencode/bo-emulator-visual-46168983764-c0ul828x/evidence/private`.

بدأ46168983764 على41556a7 بعد8اختباراتPythonناجحة وdiffcheck وdispatch204. تمpushدونforceبكلالتسليماتالمحليةالسابقة. collectorجارٍ؛ لاAndroidruntimeنتيجةبعد.

اكتمل46168284489 بالفشل الحقيقي: document-input02/03 يعيدانNullPointerException، وREAD_ONLY_DOCUMENT_OPEN0. لاgestureنجاحمثبت ولاimport/nativeboot. فحصالمصدر كشفcontentEqualsعلىgetTextالقابلللـnull؛ صُحح إلىequals(String.valueOf) معحراسui/serviceinfoومرحلةالفشل وstackفيlogcatالمشفر. هذااحتمالسببمصدر، لاstackمثبتمنالتشغيلالقديم. التاليإعادةالتحقق ثمdispatchوالنظرإلىstage/provider-open.

جامع46168284489 الأول أعادexit1/noartifact بسببghwatchHTTP502. فحصRESTبعده أكدأنrun=in_progress وأنrestoreinputsجارية، وليست نتيجةcompile/runtime. أُعيدcollectorلنفسrunدونdispatchإضافي، إلى `/tmp/opencode/bo-emulator-visual-46168284489-retry-*/evidence/private`؛ نتيجةAndroidمعلقة حتىإشعارالاكتمال.

بدأ46168284489 على `f39d476` بعد8tests وshell-check ناجحين وdispatch204. collector إلى `/tmp/opencode/bo-emulator-visual-46168284489-*/evidence/private`؛ Androidcompile/runtime للمكوّن الجديد لم يصدر بعد. راجع document-input*.txt وREAD_ONLY_DOCUMENT_OPEN والصور الفعلية.

المحاولة46167485194: ملفproviderمتاح لكنtap/ENTERلميفعّلاه، providerREAD_ONLY_DOCUMENT_OPEN0 وBlackImport0. inputviewport1080×1920/orientation0 وwindowfocusDocumentsUI؛ لا evidenceلخللدوران. AVCالمفحوصلميتضمنرفضحقنinput، فلا تُنسبالمشكلةلذلك.

أضيف FixtureUiInstrumentation إلىhelperAPK ويستهدفنفسpackageفقط، يستخدمUiAutomationالقياسي للوصوللنودgame.iso داخلDocumentsUI، ثمnearestitem_root الحقيقي بدلlabel bounds، ويحقنtouchgestureزوجًا متقاربًا؛ بعدالأوليتأكدمنبقاءالمستندقبلالثاني كيلايلمساللعبة. privateinstrumentationoutputيقولgesture-injected-not-import-proofفقط. buildfixtureيشملclassالجديد؛ موافقةSAFوشروطnativeopenوالصورلازالتضرورية. SDKcompile/runtimeالتاليانمعلقان.

بدأ46167485194 على `9520378` بعد نجاح8 اختبارات وdispatch204؛ collector إلى `/tmp/opencode/bo-emulator-visual-46167485194-*/evidence/private`. لا نتيجة بعد؛ تحقق هل READ_ONLY_DOCUMENT_OPEN وصل وهل GameImporter الأصلي استُدعي بدل تكرار tap في المنتقي.

المحاولة46166756443: provider Java/API build وinstall وrun-as ISO hash نجحا؛ الصورة الفعلية03-runtime-02 تظهر BLACK Lab ISO مع tile game.iso1.79GB. لا BlackImport/open-document في فحصlogcat المحدد، والمنتقي لم يخرج. لاnativebootأوgraphicsنجاح. أضيف explicit touchscreen tap ثم capture/XML جديد؛ KEYCODE_ENTER فقط إذا بقي المستند نفسه داخلDocumentsUI. لاEnterإذاعاد إلىapp أوXMLغيرصالح. أضيفfocuswindowلكلصورة وdumpsysinputخاصةمشفرّة، وLog ثابت READ_ONLY_DOCUMENT_OPEN للمزوّد لتحديدحصولFDopenفعلًا. unitguardلمنعEnterخارجpickerأضيف؛ إعادةالتشغيلمعلقة.

بدأ46166756443 على `a41ee76` بوضع fixture-provider، مع build للـJava DocumentsProvider قبل emulator ومن دون root.7 اختبارات source نجحت وshell/YAML صحيحة؛ لا Android compile/runtime نتيجة بعد. collector جارٍ إلى `/tmp/opencode/bo-emulator-visual-46166756443-*/evidence/private`.

المحاولة46165884207: ISOcopy/checksum وStart capture نجحا، لكن03-runtime-02 صورةسوداء. logcat الأصلي يصرح no-game-files ويتكرر AVC SELinux denied read/getattr لـgame.iso بسياقstorage_file؛ لا FATAL Java أوUnsatisfiedLinkError أوVK_ERROR في الفحص المحدد. هذا فشل fixtureprovisioning لا GPUتشخيص، ولا تُعطلSELinux.

أضيف مزود مستندات Java مستقل read-only بلاnetworkpermissions وبصلاحيةMANAGE_DOCUMENTS وgrantUriPermissions. debugfixtureAPK مخصص لاختبارSAF؛ يُملأملفISOفيprivatefilesباستعمالrun-as/ADBstdinبشكلbinary، ويُراجعSHAداخلUIDالfixture. DocumentsUIيعرضBLACK Lab ISO ثمgame.iso، ويمنحoriginalAPKالقراءة ثمGameImporterالأصليينسخإلىمجلدهبالسياقالصحيح. لا تعديلAPK الأصلي أوpermissions أوsetenforce/chcon، وworkflowلايطلبrootافتراضيًا الآن. UIloopيجربproviderrootوShow roots استنادًا لعناصرDocs، ويعالجStart capture أيضًا أثناءانتظارنسخISO.

نجحت7Python tests وفحصmanifest/shell/YAML، ولا Android SDKمحليلتجميعprovider؛ CI buildخطوةمستقلةقبلemulator. runtime/buildمعلقان قبلالدفع. الصور/logs الجديدةتظلCMSمشفرّة.

بدأ46165884207 على `04feee7` بعد نجاح6 اختبارات؛ dispatch204. collector ينتظر إلى `/tmp/opencode/bo-emulator-visual-46165884207-*/evidence/private`. الجديد يعالج نافذة الموافقة المثبتة بالصورة ولا يفترض إقلاعًا. انتظر إشعار الاكتمال ثم راجع الصور والسجلات قبل محاكيين.

المحاولة46165247520: نجح debug fixture ونسخISO/checksum في الجهاز، app process حاضر والمنتقي غيرموجود. خمس صور؛ راجعت03-runtime-02.png فوجدت capture-consent dialog بـStart capture/Play without capture، لا اللعبة. native_image_openedfalse/ baselinefalse وworkflowfailure صحيحان. لا تشخيصGPU من هذه الشاشة. أضيف اختيارStart capture داخل packageالاختبار فقط استنادًا للصورة الفعلية وإذن المالك لجمعlogs؛ تبقىrawexportsمشفرّة. اختباررفضforeignpackageأضيف. لا runtime جديد حتىdispatch.

بدأ46165247520 على `56da67d` بوضع debug-emulator-fixture بعد نجاح5 اختبارات، منها رفض استهداف هاتف حقيقي. collector جارٍ إلى `/tmp/opencode/bo-emulator-visual-46165247520-*/evidence/private`؛ انتظر إشعار الاكتمال دون polling، ثم راجع الصور. لا إقلاع أو رسم مثبت بعد.

المحاولة46164854667: workflow failure، launchtrue وصورة00، لكن test-d للمجلد أعاد1 بلاstderr ولم يُنسخISO. لا تمييز قاطع بين عدم وجوده أو وصولshell المحجوب. أضيف `--emulator-root-fixture` صريح في workflow لتجهيز بيانات emulator فقط، يشترط serial emulator-* وro.kernel.qemu1 قبلadbroot ثميتحققid0؛ لا root لجهاز مالك أو تغييرAPKpermissions. يقرأstorage-probe مشفرًا ثم ينشئassetsالمطلوب وينسخISOكالمعتاد. SAF يبقى اختبارًا منفصلًا غيرمقبول. أضيفunitرفضالهواتف.

بدأ [46164854667](https://github.com/alwansan/BO/actions/runs/46164854667) على`4f0c1fd` بعد4testsنجحت؛ dispatchRESTباستخدامworkflowID المسجل أعاد204 دون أي تغييرmain. أضيف collector عام المصدر `coop/android_visual_lab/collect.py` ينتظرgh-run-watch، ينزلciphertext، يفك محليًا، يحد archive5000ملف/2GiB ويستخدمtar datafilter. يحتاجGH_TOKEN من بيئة المالك ومفتاح محلي، ولا يخزنهما في المصدر. watcher جارٍ ويكتب الدليل إلى `/tmp/opencode/bo-emulator-visual-46164854667-*/evidence/private` إن توفّر. النتيجة معلقة.

المحاولة46164486725 فشلت قبل launch/screenshots: adb-errors المشفر يظهر mkdir داخل Android/data للتطبيق Permission denied؛ installنجح. عُدّل الترتيب وفق BlackActivity.onCreate/getExternalFilesDir الذي ينشئassets: launch أولًا وصورة00-before-provision، ثم test-d للمجلد بدل mkdir منshell، ثم ISO.part/checksum/rename وforce-stop/relaunch للتطبيق الاختباري فقط. لا root أو تغيير permissions أو app code. إعادة التشغيل معلقة قبل نشر runner.

بدأ retry [46164486725](https://github.com/alwansan/BO/actions/runs/46164486725) على `c66b316` بوضعapp-external، آخر حالةin_progress. watcher محلي بحد40دقيقة سيحفظ ciphertext ويفك الدليل في `/tmp/opencode/bo-emulator-visual-46164486725-*/private`. لا نتائج جديدة قبل completion/مراجعة الصور.

- run46163536547 انتهى workflow success وأنتج14PNG وvideo وlogs مشفرة؛ نُزلت وفُكت محليًا إلى `/tmp/opencode/bo-emulator-visual-46163536547-t0w9riob/private`.
- راجعت 01-launch.png: شاشة BLACK التجريبية Choose ISO فعلية landscape1920×1080. راجعت03-runtime-02.png: DocumentsUI Recent portrait1080×1920 معgame.iso1.79GB. XML يؤكد المنتقي ما زال مفتوحًا. لذلك iso_filename_selected=true كان مجرد tap، لا استيراد أو game boot.
- ABIlist يتضمن ARM64/native bridge libndk_translation.so، APKثبت وapp process موجود. لا FATAL EXCEPTION في logcat المفحوص، لكن لا دليل native image open أو game pixels. system SecurityException/FileNotFound لم تُنسب للعبة؛ لا تعميم.
- أصلح runner: snapshot/summary يميز picker-still-visible، وbaseline_ready يشترط native Game:image log وapp process ومغادرة المنتقي. لا يدعي rendered gameplay من ذلك؛ تبقى مراجعة الصور لازمة.
- أضيف mode app-external للتجربة التالية: بعد install، ISO إلى المسار المدعوم من BlackActivity baseline `Android/data/<package>/files/assets/game.iso`، مع SHA256 داخل الجهاز وrename من.part، دون private-data access أو تغيير apppermissions. هذا fixture provisioning وليس SAF acceptance. وضعsaf يبقى خيارًا مستقلًا.
- نجحت4tests وreplay لاكتشاف التوقف باستعمال XML الحقيقي، وYAML/bash checks. لم تبدأ المحاولة التالية قبل دفع workflow.

- توجيه المالك: استعمل CP visual QA مرجعًا، أدخل ISO إلى المحاكي واجمع screenshots/video/logs، ثم محاكيين إن أمكن، واحتفظ بالأدوات والقرارات في المشروع.
- أضيف workflow manual وأداة runner واختبارات محلية. source parts تُقرأ من المسار الذي حدده المالك مع manifest hash/XBE pin. APK preview المعروف baseline فقط؛ لا تفعيل Work62 افتراضيًا أو ادعاء عالم مشترك.
- نجحت3 unit tests (PNG boundaries/UI selector/foreign package refusal) وYAML/bash syntax وفحص سياسة artifact المشفر. مراجعة CP run46155351614 أكدت success وcommit7ddbcf…، وBO smoke45829168176 نجح سابقًا لـJNI ARM64 فقط.
- يلزم تجهيز secret CMS داخل GitHub Actions، ثم dispatch للمختبر؛ لم تصل نتائج emulator بعد. تُحفظ الصور/الفيديو والسجلات الخام مشفرة، ولا ISO/APK plaintext artifact.
- Work62 لم يُهمل: اختبار ABORT للمحول المدمج الأخير انتهى timeout124/minimum_frames7080 قبل أي markers، وpost-readback لم يُشغّل بسبب توقف السلسلة. النجاح المطابق السابق لا يعني نجاح هذا الزوج؛ يُستأنف بعد فحص بيئة Android البصرية.
- التالي تشغيل baseline على محاكي واحد، تنزيل ciphertext وفك الصور محليًا لتحليل import/graphics/crash، ثم تصميم اتصال محاكيين من الدليل لا التخمين. لا طلب هاتف جديد الآن.

- رُفع المصدر `b949313`، وsecret CMS أُعد عبرstdin دون طباعة المفتاح. أول workflow_dispatch أعاد404 لأن الـworkflow غير مسجل على default branch. لم يُعدل main؛ أضيف push bootstrap ضيق لملف workflow فقط على experiment/black-coop، مع fallback APK run/hash مثبتين عند غياب inputs. لا emulator نتيجة بعد.

- بدأ [run46163536547](https://github.com/alwansan/BO/actions/runs/46163536547) على `fa10348`، آخر حالة in_progress. تحقق manifest metadata39parts/1793179648B/SHA256 `f6d15ff277eb19ef4fb9092e245599c7ae68f5a49c6ac7db60934a32ec246c62`؛ restore runner مطلوب ليحسم التطابق الفعلي. background gh-run-watch سيحمّل artifact عند اكتماله ويفك archive إلى مجلد خاص في `/tmp/opencode/bo-emulator-visual-46163536547-*/private` إن وُجد. لا تكرر polling؛ انتظر completion ثم اقرأ الصور عبر read tool وحلل raw logs محليًا فقط.

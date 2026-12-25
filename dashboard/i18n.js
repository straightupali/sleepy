/* PROPOSED Arabic (right-to-left) support with a language switch at the top of Settings.
   English text stays in the page; this layer swaps text nodes and attributes through a dictionary and
   re-translates whatever the page's own script writes later. The choice is kept per phone (localStorage). */
(function () {
'use strict';
var $ = function (id) { return document.getElementById(id); };
var LANG = 'en'; try { LANG = localStorage.sleepyLang === 'ar' ? 'ar' : 'en'; } catch (e) {}

var D = {
  // header, tabs
  'Sleepy': 'سليبي', 'Home': 'الرئيسية', 'Trends': 'الاتجاهات', 'Controls': 'التحكم', 'Settings': 'الإعدادات',
  'Connected': 'متصل', 'Not connected': 'غير متصل', 'Setup mode': 'وضع الإعداد', 'Connecting…': 'جارٍ الاتصال…',
  // home
  'Your room right now': 'غرفتك الآن', 'Great': 'ممتازة', 'Good': 'جيدة', 'Fair': 'مقبولة', 'Needs attention': 'تحتاج إلى انتباه', 'Checking…': 'جارٍ الفحص…', 'No reading': 'لا توجد قراءة',
  'Last night {0} out of 100 · {1} h tracked': 'الليلة الماضية {0} من 100 · {1} ساعة مسجلة', 'Last night: not enough data yet': 'الليلة الماضية: لا توجد بيانات كافية بعد',
  'Conditions are great. Nothing to fix.': 'الأجواء ممتازة. لا شيء يحتاج إلى إصلاح.',
  'It is a little cold. Warm the room up.': 'الغرفة باردة قليلًا. قم بتدفئتها.',
  'It is warm. Cool the room or open a window.': 'الغرفة دافئة. برّد الغرفة أو افتح نافذة.',
  'The air is stuffy. Open a window for a few minutes.': 'الهواء خانق. افتح نافذة لبضع دقائق.',
  'Air is dry. A humidifier or a bowl of water helps.': 'الهواء جاف. مرطّب هواء أو وعاء ماء يساعد.',
  'Air is humid. Ventilate or use a dehumidifier.': 'الهواء رطب. قم بالتهوية أو استخدم مزيل رطوبة.',
  'Sensor not reading.': 'المستشعر لا يقرأ.', 'The air is stuffy. Open a window.': 'الهواء خانق. افتح نافذة.', 'The room is too warm. Cool it down.': 'الغرفة حارة جدًا. قم بتبريدها.',
  'Readings': 'القراءات', 'Temperature': 'درجة الحرارة', 'Humidity': 'الرطوبة', 'Air quality': 'جودة الهواء', 'Light': 'الإضاءة',
  'Comfortable': 'مريحة', 'Too warm': 'حارة جدًا', 'Too cold': 'باردة جدًا', 'Dry': 'جافة', 'Humid': 'رطبة', 'Fresh': 'نقي', 'Getting stuffy': 'يبدأ بالاختناق', 'Stuffy': 'خانق',
  'Dark': 'مظلمة', 'Dim': 'خافتة', 'Bright': 'ساطعة',
  'Focus timer': 'مؤقت التركيز', 'Focus (minutes)': 'التركيز (بالدقائق)', 'Break (minutes)': 'الاستراحة (بالدقائق)', 'Stopped': 'متوقف', 'START': 'ابدأ', 'STOP': 'إيقاف', 'Less': 'أقل', 'More': 'أكثر',
  // controls
  'Night light': 'ضوء الليل', 'On': 'تشغيل', 'Quick colours': 'ألوان سريعة', 'Colour': 'اللون', 'Brightness': 'السطوع', 'Amber': 'كهرماني', 'App appearance': 'مظهر التطبيق', 'Light mode': 'فاتح', 'Dark mode': 'داكن', 'Automatic': 'تلقائي', 'Sleepy screen colour': 'لون شاشة سليبي', 'Warm white': 'أبيض دافئ', 'My colours': 'ألواني', 'Pick a colour': 'اختر لونًا', 'Save current colour': 'احفظ اللون الحالي', 'Edit': 'تعديل', 'Done': 'تم', 'Lights are off': 'الإضاءة مطفأة', 'Tap + to save the current colour.': 'المس + لحفظ اللون الحالي.', 'Delete colour': 'حذف اللون', 'Night light preview': 'معاينة ضوء الليل', 'Custom colour': 'لون مخصص', 'Colour {0}': 'اللون {0}', 'Sunset': 'غروب', 'Forest': 'غابة', 'Ocean': 'محيط', 'Lavender': 'لافندر', 'Rose': 'وردي',
  'Bedtime and wake-up': 'وقت النوم والاستيقاظ', 'Bedtime': 'وقت النوم', 'Wake up': 'وقت الاستيقاظ', 'Play chimes': 'تشغيل نغمات التنبيه', 'Display': 'الشاشة', 'Adjust automatically': 'ضبط تلقائي',
  // trends
  'Temp': 'الحرارة', 'Air': 'الهواء', '2 hours': 'ساعتان', '7 days': '7 أيام', 'Latest values': 'آخر القيم', 'collecting data...': 'جارٍ جمع البيانات...', 'now': 'الآن', 'Now': 'الآن',
  'Lines use separate scales. Drag to read values. Tap a name to hide it.': 'لكل خط مقياس مستقل. اسحب لقراءة القيم. المس اسمًا لإخفاء خطه.',
  'Room conditions between bedtime and wake time.': 'ظروف الغرفة بين وقت النوم ووقت الاستيقاظ.', 'Sleep advice': 'نصائح النوم', 'Get advice': 'احصل على نصيحة', 'Get advice every morning': 'نصيحة كل صباح', 'Save': 'حفظ',
  'Sends readings (no personal info) to Groq or Claude. Runs on your first visit after wake time.': 'يرسل القراءات (بدون أي معلومات شخصية) إلى Groq أو Claude. يعمل عند أول زيارة بعد وقت الاستيقاظ.',
  'Thinking...': 'جارٍ التفكير...', 'Good morning. Analyzing last night...': 'صباح الخير. جارٍ تحليل الليلة الماضية...',
  'Paste your Groq (gsk_...) or Anthropic API key below and tap Save first.': 'الصق مفتاح Groq أو Anthropic بالأسفل ثم المس «حفظ» أولًا.',
  // settings
  'Set once. Daily controls are on Controls.': 'اضبطها مرة واحدة. أدوات الاستخدام اليومي في «التحكم».',
  'Alerts and wake-up': 'التنبيهات والاستيقاظ', 'Warnings and the sunrise light': 'التحذيرات وضوء الشروق',
  'Look and time': 'المظهر والوقت', 'Colour theme, date and time': 'لون التطبيق والتاريخ والوقت',
  'WiFi and PIN': 'الواي فاي ورمز PIN', 'Connect Sleepy and protect the page': 'اربط سليبي بالشبكة واحمِ الصفحة',
  'Advanced': 'متقدم', 'Most people never need these': 'معظم المستخدمين لا يحتاجونها',
  'Warnings and light': 'التحذيرات والضوء', 'Warn me about stuffy or hot air': 'نبّهني عند الهواء الخانق أو الحار', 'Wake-up light': 'ضوء الاستيقاظ', 'Wake-up light timing': 'توقيت ضوء الاستيقاظ',
  'Fade in, minutes before wake-up': 'يبدأ بالتدرج قبل الاستيقاظ (دقائق)', 'Stay on, minutes after wake-up': 'يبقى مضاءً بعد الاستيقاظ (دقائق)',
  'Fades up before wake time, then stays on.': 'يزداد تدريجيًا قبل وقت الاستيقاظ ثم يبقى مضاءً.',
  'Colour theme': 'لون التطبيق', 'Dark screen': 'شاشة داكنة', 'Date and time': 'التاريخ والوقت', 'Set from this phone': 'اضبط من هذا الهاتف',
  'WiFi': 'الواي فاي', 'Find networks': 'بحث عن الشبكات', 'Connect': 'اتصال', 'Network name': 'اسم الشبكة', 'Password': 'كلمة المرور',
  'Joining...': 'جارٍ الاتصال...', 'Failed to send': 'فشل الإرسال', "Couldn't join. Check the password.": 'تعذّر الاتصال. تحقق من كلمة المرور.',
  'Joined! Open http://sleepy.local': 'تم الاتصال! افتح http://sleepy.local',
  'Hotspot closed: Sleepy probably joined. Reconnect your phone to your WiFi and open http://sleepy.local': 'أُغلقت نقطة الاتصال: على الأرجح اتصل سليبي بالشبكة. أعد ربط هاتفك بالواي فاي وافتح http://sleepy.local',
  'Not connected. Hotspot "Sleepy" is on.': 'غير متصل. نقطة الاتصال "Sleepy" تعمل.',
  'Change PIN': 'تغيير رمز PIN', 'Current PIN': 'الرمز الحالي', 'New PIN (6 digits)': 'الرمز الجديد (6 أرقام)',
  'Enter Sleepy PIN': 'أدخل رمز PIN الخاص بسليبي', 'Unlock': 'فتح', 'The 6 digits on Sleepy: Settings > MORE': 'الأرقام الستة المعروضة على سليبي: الإعدادات > المزيد',
  'Wrong PIN': 'رمز PIN خاطئ', 'Too many tries, wait 30 s': 'محاولات كثيرة، انتظر 30 ثانية',
  'Alert levels': 'مستويات التنبيه', 'Alerts stop at the lower level so they do not flicker.': 'يتوقف التنبيه عند المستوى الأدنى لتجنب التذبذب.',
  'Air alert starts at': 'يبدأ تنبيه الهواء عند', 'Air alert stops below': 'يتوقف تنبيه الهواء دون', 'Heat alert starts at': 'يبدأ تنبيه الحرارة عند', 'Heat alert stops below': 'يتوقف تنبيه الحرارة دون',
  'Comfort ranges': 'نطاقات الراحة', 'Scores lose points outside these ranges.': 'تنخفض الدرجات خارج هذه النطاقات.',
  'Comfortable temperature from': 'درجة الحرارة المريحة من', 'Comfortable temperature up to': 'درجة الحرارة المريحة حتى', 'Comfortable humidity from': 'الرطوبة المريحة من', 'Comfortable humidity up to': 'الرطوبة المريحة حتى',
  'Sensor correction': 'تصحيح المستشعرات', 'Added to every reading.': 'يُضاف إلى كل قراءة.', 'Temperature correction': 'تصحيح الحرارة', 'Humidity correction': 'تصحيح الرطوبة',
  'Air sensor now': 'قراءة مستشعر الهواء الآن', 'Calibrate air sensor': 'معايرة مستشعر الهواء', 'Run after airing the room for 10 minutes.': 'نفّذها بعد تهوية الغرفة لمدة 10 دقائق.', 'Defaults': 'الافتراضي',
  'Setup hotspot password': 'كلمة مرور نقطة الإعداد', 'Used when Sleepy cannot find your WiFi.': 'تُستخدم عندما لا يجد سليبي شبكة الواي فاي.',
  'Sleep advice key': 'مفتاح نصائح النوم', 'Needed once for Sleep advice. Stays on this phone.': 'مطلوب مرة واحدة لنصائح النوم. يبقى على هذا الهاتف.',
  'About': 'حول الجهاز', 'Firmware': 'البرنامج الثابت', 'Address': 'العنوان', 'Uptime': 'مدة التشغيل', 'Free memory': 'الذاكرة الحرة', 'History stored': 'السجل المحفوظ',
  'Maintenance': 'الصيانة', 'Reboot Sleepy': 'إعادة تشغيل سليبي', 'Clear history': 'مسح السجل', 'Factory reset': 'إعادة ضبط المصنع', 'Red buttons need a second tap.': 'الأزرار الحمراء تحتاج إلى لمسة ثانية.',
  'Tap again to confirm': 'المس مرة أخرى للتأكيد', '(hotspot)': '(نقطة الإعداد)',
  'Saved': 'تم الحفظ', 'Back to defaults': 'عادت إلى الافتراضي', 'Calibrated: the current air now reads 400 ppm': 'تمت المعايرة: الهواء الحالي يقرأ الآن 400 ppm', 'PIN changed': 'تم تغيير الرمز',
  'Rebooting… Sleepy is back in a few seconds.': 'جارٍ إعادة التشغيل… يعود سليبي بعد ثوانٍ.', 'History cleared.': 'تم مسح السجل.', 'Factory reset done. PIN is 123456 again.': 'تمت إعادة الضبط. رمز PIN عاد إلى 123456.',
  'Saved. Takes effect the next time the hotspot starts.': 'تم الحفظ. يسري عند تشغيل النقطة في المرة القادمة.',
  'Current PIN is wrong': 'الرمز الحالي خاطئ', 'New PIN must be 6 digits': 'يجب أن يتكون الرمز الجديد من 6 أرقام', 'Hotspot password must be 8-63 characters': 'يجب أن تتكون كلمة المرور من 8 إلى 63 حرفًا',
  'CO2 off level must be below the on level': 'مستوى الإيقاف يجب أن يكون أقل من مستوى البدء', 'Heat off level must be below the on level': 'مستوى الإيقاف يجب أن يكون أقل من مستوى البدء',
  'Temperature range: low must be below high': 'نطاق الحرارة: الحد الأدنى يجب أن يكون أقل من الأعلى', 'Humidity range: low must be below high': 'نطاق الرطوبة: الحد الأدنى يجب أن يكون أقل من الأعلى',
  'min': 'دقيقة',
  // preview chrome
  'PREVIEW · sample data': 'معاينة · بيانات تجريبية', 'Simulated device': 'جهاز محاكى', 'Sample data, no real Sleepy is connected, and AI replies are simulated.': 'بيانات تجريبية، لا يوجد سليبي حقيقي متصل، وردود الذكاء الاصطناعي محاكاة.',
  'Built from straightupali/sleepy': 'مبني من straightupali/sleepy', 'PIN: 123456': 'رمز PIN: 123456', 'Try a scenario': 'جرّب حالة', 'Normal': 'عادي', 'Stuffy air': 'هواء خانق', 'Hot room': 'غرفة حارة', 'Hotspot': 'نقطة الإعداد', 'Sensor fault': 'عطل المستشعر', 'Show PIN screen': 'عرض شاشة PIN',
  // attributes
  'Room score': 'درجة الغرفة', 'Sections': 'الأقسام', 'secured': 'محمية', 'Quick colours ': 'ألوان سريعة',
  'Air & heat alerts': 'تنبيهات الهواء والحرارة', 'Analyze automatically each morning': 'نصيحة كل صباح', 'Auto (room light)': 'ضبط تلقائي', 'Chimes': 'نغمات التنبيه', 'Dark background': 'شاشة داكنة', 'Power': 'تشغيل', 'Sunrise wake light': 'ضوء الاستيقاظ',
  'Groq or Anthropic API key (stays on this phone)': 'مفتاح Groq أو Anthropic (يبقى على هذا الهاتف)'
};
Object.assign(D, {
  'Units and clock': 'الوحدات والساعة', 'Warnings': 'التحذيرات', 'Sleep advice setup': 'إعداد نصائح النوم', 'PIN and hotspot': 'رمز PIN ونقطة الاتصال',
  'About this device': 'حول هذا الجهاز', 'Backup and reset': 'النسخ الاحتياطي وإعادة الضبط', 'Screen brightness': 'سطوع الشاشة', 'Sleepy screen colour': 'لون شاشة سليبي',
  'Air alert level (ppm CO2)': 'مستوى تنبيه الهواء (ppm ثاني أكسيد الكربون)', 'Heat alert level (°C)': 'مستوى تنبيه الحرارة (°C)',
  'Stay quiet during sleep hours': 'الصمت أثناء ساعات النوم', 'Fade in (minutes)': 'مدة التدرج (دقائق)', 'Stay on after (minutes)': 'يبقى مضاءً بعد (دقائق)',
  'Sunrise': 'شروق الشمس', 'Warm white': 'أبيض دافئ', 'Soft pink': 'وردي هادئ', 'Cool white': 'أبيض بارد',
  'Temperature unit': 'وحدة الحرارة', 'Clock format': 'تنسيق الساعة', '12 h': '12 ساعة', '24 h': '24 ساعة',
  'These only change this page, not the Sleepy screen.': 'هذه تغيّر هذه الصفحة فقط وليس شاشة سليبي.',
  'A red banner shows when a limit is passed. Sleepy stays silent.': 'يظهر شريط أحمر عند تجاوز الحد. يبقى سليبي صامتًا.',
  'A red banner shows when a limit is passed. Beeps stay silent in sleep hours if the switch is on.': 'يظهر شريط أحمر عند تجاوز الحد. تبقى التنبيهات الصوتية صامتة في ساعات النوم إذا كان المفتاح مفعّلًا.',
  'Needs a bedtime and wake-up time. Fades in before wake time.': 'يحتاج إلى وقت نوم ووقت استيقاظ. يزداد تدريجيًا قبل وقت الاستيقاظ.',
  'Advice runs on your first visit after wake time.': 'تُعرض النصيحة عند أول زيارة بعد وقت الاستيقاظ.',
  'Erases all settings, WiFi login and history, then restarts Sleepy.': 'يمسح كل الإعدادات وبيانات الواي فاي والسجل ثم يعيد تشغيل سليبي.',
  'Download backup': 'تنزيل نسخة احتياطية', 'Restore backup': 'استعادة نسخة', 'Reset device': 'إعادة ضبط الجهاز', 'Saves your settings as a file.': 'يحفظ إعداداتك في ملف.',
  'Backup downloaded.': 'تم تنزيل النسخة الاحتياطية.', 'Settings restored.': 'تمت استعادة الإعدادات.', 'That file is not a Sleepy backup.': 'هذا الملف ليس نسخة احتياطية لسليبي.',
  'New 6-digit PIN': 'رمز PIN جديد (6 أرقام)', 'Change': 'تغيير', 'New hotspot password (8+ characters)': 'كلمة مرور جديدة لنقطة الاتصال (8 أحرف فأكثر)',
  'The hotspot password applies the next time the hotspot opens.': 'تسري كلمة مرور نقطة الاتصال عند فتحها في المرة القادمة.',
  'The PIN must be exactly 6 digits.': 'يجب أن يتكون الرمز من 6 أرقام بالضبط.',
  'PIN changed. It is also shown on Sleepy under Settings > MORE.': 'تم تغيير الرمز. وهو معروض أيضًا على سليبي في الإعدادات > المزيد.',
  'Use 8 to 63 characters.': 'استخدم من 8 إلى 63 حرفًا.',
  'Hotspot password changed. It applies the next time the hotspot opens.': 'تم تغيير كلمة المرور. تسري عند فتح نقطة الاتصال في المرة القادمة.',
  'Could not change the PIN.': 'تعذّر تغيير الرمز.',
  'Groq model (blank = automatic)': 'نموذج Groq (فارغ = تلقائي)', 'Clear key': 'مسح المفتاح', 'No key saved': 'لا يوجد مفتاح محفوظ', 'Groq key saved': 'تم حفظ مفتاح Groq', 'Claude key saved': 'تم حفظ مفتاح Claude', 'Save': 'حفظ',
  'Resetting. Sleepy restarts with a new PIN, shown on its screen (Settings > MORE). Then join the Sleepy hotspot and open 192.168.4.1.': 'جارٍ إعادة الضبط. يعيد سليبي التشغيل برمز PIN جديد يظهر على شاشته (الإعدادات > المزيد). بعدها اتصل بنقطة الاتصال Sleepy وافتح 192.168.4.1.',
  'Erase ALL settings, the WiFi login and the history, then restart Sleepy?': 'مسح كل الإعدادات وبيانات الواي فاي والسجل ثم إعادة تشغيل سليبي؟',
  'No sensor signal: air values are simulated': 'لا توجد إشارة من المستشعر: قيم الهواء محاكاة', 'Real air sensor reading': 'قراءة حقيقية من مستشعر الهواء',
  'WiFi signal': 'إشارة الواي فاي', 'Air sensor': 'مستشعر الهواء', 'Free memory': 'الذاكرة الحرة', 'History stored': 'السجل المحفوظ', 'Not connected': 'غير متصل', 'loading...': 'جارٍ التحميل...',
  'Resetting': 'جارٍ إعادة الضبط', 'Choose a colour': 'اختر لونًا', 'Colours, units, date and time': 'الألوان والوحدات والتاريخ والوقت',
  'Analyze each morning': 'نصيحة كل صباح', 'No beep in sleep hours': 'الصمت أثناء ساعات النوم',
  // reminders and the AI helpers
  'Reminders': 'التذكيرات', 'Reminder': 'تذكير', 'Dismiss': 'إغلاق', "What? (e.g. Mom's birthday)": 'ماذا؟ (مثلًا: عيد ميلاد أمي)',
  'Once': 'مرة واحدة', 'Every day': 'كل يوم', 'Every week': 'كل أسبوع', 'Every month': 'كل شهر', 'Every year': 'كل سنة',
  'At the time': 'في الموعد', '10 min before': 'قبل 10 دقائق', '1 hour before': 'قبل ساعة', '1 day before': 'قبل يوم', '1 week before': 'قبل أسبوع',
  'Add': 'إضافة', 'Delete': 'حذف', 'No reminders yet.': 'لا توجد تذكيرات بعد.', 'Type what to remind you about.': 'اكتب ما تريد التذكير به.',
  'Pick a date and time.': 'اختر التاريخ والوقت.', 'That time has already passed.': 'هذا الوقت قد مضى.', 'Sleepy holds up to 16 reminders.': 'يتسع سليبي لـ 16 تذكيرًا كحد أقصى.',
  'Summarize my schedule': 'لخّص جدولي', 'Reading your schedule...': 'جارٍ قراءة جدولك...',
  'The summary sends your reminder texts from this phone to Groq or Claude.': 'يرسل التلخيص نصوص تذكيراتك من هذا الهاتف إلى Groq أو Claude.',
  'Too late to alert that early. Pick a shorter alert time.': 'فات وقت التنبيه المبكر. اختر وقت تنبيه أقصر.',
  'Assistant': 'المساعد', 'Send': 'إرسال', 'New chat': 'محادثة جديدة', 'Ask Sleepy anything...': 'اسأل سليبي أي شيء...',
  "Ask about your room, your sleep, your reminders or Sleepy itself. It sees Sleepy's live data.": 'اسأل عن غرفتك أو نومك أو تذكيراتك أو عن سليبي نفسه. يرى بيانات سليبي المباشرة.',
  'How was my room last night?': 'كيف كانت غرفتي الليلة الماضية؟', "What's on my schedule this week?": 'ما الذي في جدولي هذا الأسبوع؟', 'What should I change before bed?': 'ماذا أغيّر قبل النوم؟',
  "Your messages and Sleepy's data go from this phone to Groq or Claude.": 'تُرسل رسائلك وبيانات سليبي من هذا الهاتف إلى Groq أو Claude.',
  "Hi, I'm Sleepy.": 'مرحبًا، أنا سليبي.', 'Ask me about your room or your sleep, or tell me what to change: lights, reminders, bedtime.': 'اسألني عن غرفتك أو نومك، أو أخبرني بما تريد تغييره: الإضاءة أو التذكيرات أو وقت النوم.',
  'Message Sleepy': 'راسل سليبي', 'Knows your room right now. Changes things only after you tap Do it.': 'يعرف حالة غرفتك الآن. لا يغيّر شيئًا إلا بعد أن تلمس «نفّذ».',
  'Turn the night light on, warm and dim': 'شغّل ضوء الليل بلون دافئ وخافت', 'Light on at 9 pm every evening, off at 11:30 pm': 'شغّل الضوء الساعة 9 مساءً كل يوم وأطفئه 11:30 مساءً',
  'Add your Groq or Anthropic key first: Settings > Advanced > Sleep advice setup.': 'أضف مفتاح Groq أو Anthropic أولًا: الإعدادات > متقدم > إعداد نصائح النوم.',
  'Light schedule': 'جدول الإضاءة', 'Turn on': 'تشغيل', 'Turn off': 'إطفاء', 'Mon to Fri': 'الاثنين إلى الجمعة', 'Sat and Sun': 'السبت والأحد', 'Sun to Thu': 'الأحد إلى الخميس', 'Fri and Sat': 'الجمعة والسبت',
  'Sundays': 'كل أحد', 'Mondays': 'كل اثنين', 'Tuesdays': 'كل ثلاثاء', 'Wednesdays': 'كل أربعاء', 'Thursdays': 'كل خميس', 'Fridays': 'كل جمعة', 'Saturdays': 'كل سبت',
  'No light times yet.': 'لا توجد أوقات إضاءة بعد.', 'Pick a time.': 'اختر الوقت.', 'Sleepy holds up to 8 light times.': 'يتسع سليبي لـ 8 أوقات إضاءة كحد أقصى.',
  'Sleepy switches the night light at these times. You can also ask Sleepy in the chat.': 'يشغّل سليبي ضوء الليل أو يطفئه في هذه الأوقات. يمكنك أيضًا أن تطلب ذلك من سليبي في المحادثة.',
  'A small red sign shows at the top when a limit is passed. Sleepy does not beep for these.': 'تظهر علامة حمراء صغيرة في الأعلى عند تجاوز الحد. لا يصدر سليبي صوتًا لها.',
  'Warning': 'تحذير', 'Dismiss reminder': 'إغلاق التذكير',
  "Predict tonight's score": 'توقّع درجة الليلة', 'Predicting tonight...': 'جارٍ توقّع الليلة...',
  'Sleepy rings and shows a reminder on its screen. Text in other languages shows there as "Reminder (see phone)".': 'يرنّ سليبي ويعرض التذكير على شاشته. النص بغير الإنجليزية يظهر هناك بعبارة "Reminder (see phone)".'
});
// the PC tab: link, macro deck, PC screen
Object.assign(D, {
  'PC': 'الحاسوب', 'Your PC': 'حاسوبك', 'How to connect': 'طريقة الاتصال',
  'On your PC, open the pc folder of the Sleepy project and double-click setup.bat.': 'على حاسوبك، افتح مجلد pc داخل مشروع سليبي وانقر مرتين على setup.bat.',
  'Type the PIN: the 6 digits on Sleepy under Settings > MORE.': 'اكتب رمز PIN: الأرقام الستة المعروضة على سليبي في الإعدادات > المزيد.',
  'To start it with Windows, right-click the moon next to the clock.': 'ليعمل مع بدء Windows، انقر بالزر الأيمن على رمز القمر بجانب الساعة.',
  'Your PC and Sleepy have to be on the same WiFi.': 'يجب أن يكون حاسوبك وسليبي على شبكة الواي فاي نفسها.',
  'Open Now playing when music starts': 'فتح «يعمل الآن» عند بدء الموسيقى', 'Show Windy when I call her': 'إظهار ويندي عندما أناديها',
  'Previous song': 'المقطع السابق', 'Next song': 'المقطع التالي', 'Play or pause': 'تشغيل أو إيقاف مؤقت', 'Volume down': 'خفض الصوت', 'Volume up': 'رفع الصوت', 'Sound on or off': 'كتم الصوت أو تشغيله',
  'Macro deck': 'أزرار الماكرو', 'Tap a button to change it.': 'المس زرًا لتعديله.', 'Now tap the place it should go.': 'المس الآن المكان الجديد للزر.',
  'Start from': 'ابدأ من', 'Ready-made buttons...': 'أزرار جاهزة...', 'Everyday': 'يومية', 'Apps and websites': 'تطبيقات ومواقع', 'Calls and games': 'مكالمات وألعاب', 'Coding': 'برمجة', 'Steps': 'خطوات',
  'Name on the button': 'الاسم على الزر', 'What it does': 'ماذا يفعل',
  'Press keys': 'ضغط مفاتيح', 'Type text': 'كتابة نص', 'Open an app, file or website': 'فتح تطبيق أو ملف أو موقع', 'Music and volume': 'الموسيقى والصوت', 'Lock, sleep, microphone': 'القفل والسكون والميكروفون', 'Several steps': 'عدة خطوات', 'Run a command': 'تنفيذ أمر', 'Control Sleepy': 'التحكم بسليبي',
  'Record': 'تسجيل', 'Press keys...': 'اضغط المفاتيح...', 'Icon': 'الأيقونة', 'none': 'بدون', 'Try it': 'جرّبه', 'Move': 'نقل', 'Show on Sleepy': 'عرض على سليبي',
  'For example ctrl+shift+s, win+e or f13. Two in a row: ctrl+k ctrl+s': 'مثلًا ctrl+shift+s أو win+e أو f13. اثنان متتاليان: ctrl+k ctrl+s',
  'Your PC types this. Anyone with the PIN can read it here, so no passwords.': 'يكتب حاسوبك هذا النص. يمكن لمن يعرف رمز PIN قراءته هنا، فلا تضع كلمات مرور.',
  'For example https://claude.ai, spotify:, notepad or C:\\Games\\game.exe': 'مثلًا https://claude.ai أو spotify: أو notepad أو C:\\Games\\game.exe',
  'Runs hidden on your PC, like a line in cmd.': 'يُنفَّذ مخفيًا على حاسوبك، مثل سطر في cmd.',
  'One step per line: key ctrl+c, wait 300, text hello, open notepad, media next, sys lock': 'خطوة في كل سطر: key ctrl+c ثم wait 300 ثم text hello ثم open notepad ثم media next ثم sys lock',
  'Volume repeats while you hold the button. Sound on or off is red while muted.': 'يستمر تغيير الصوت ما دمت تضغط الزر. زر كتم الصوت أحمر عند الكتم.', 'The microphone button is red while it is muted.': 'زر الميكروفون أحمر عندما يكون مكتومًا.', 'Works without the PC.': 'يعمل بدون الحاسوب.',
  'Lock the PC': 'قفل الحاسوب', 'Turn the screen off': 'إطفاء شاشة الحاسوب', 'Put the PC to sleep': 'وضع الحاسوب في السكون', 'Microphone on or off': 'كتم الميكروفون أو تشغيله',
  'Night light on or off': 'تشغيل ضوء الليل أو إطفاؤه', 'Start or stop the focus timer': 'بدء مؤقت التركيز أو إيقافه', 'Dark or light screen': 'شاشة داكنة أو فاتحة', 'Screen brighter': 'زيادة سطوع الشاشة', 'Screen darker': 'خفض سطوع الشاشة',
  'Clock': 'الساعة', 'Chart': 'الرسم البياني', 'Now playing': 'يعمل الآن', 'PC numbers': 'أرقام الحاسوب',
  'Theme colour': 'لون السمة', 'Red': 'أحمر', 'Yellow': 'أصفر', 'Green': 'أخضر', 'Cyan': 'سماوي', 'Blue': 'أزرق', 'Violet': 'بنفسجي', 'Pink': 'وردي', 'White': 'أبيض',
  'Type or record the keys first.': 'اكتب المفاتيح أو سجّلها أولًا.', 'Fill in what it should do.': 'اكتب ما يجب أن يفعله الزر.', 'Too long. 160 characters fit.': 'النص طويل جدًا. الحد 160 حرفًا.',
  "Saved. Sleepy's screen has only English letters, so this button shows just its icon.": 'تم الحفظ. شاشة سليبي لا تعرض إلا الأحرف الإنجليزية، لذلك يظهر على الزر رمزه فقط.',
  'Trying...': 'جارٍ التجربة...', 'Look at your PC: it asks if this button is allowed.': 'انظر إلى حاسوبك: يسألك إن كان هذا الزر مسموحًا.', 'The PC did not answer.': 'لم يرد الحاسوب.',
  'Nothing to do': 'لا يوجد ما يفعله الزر', 'Too long': 'النص طويل جدًا', 'Storage is full': 'الذاكرة ممتلئة', 'PC not connected': 'الحاسوب غير متصل', 'Empty button': 'زر فارغ', 'Unknown action': 'إجراء غير معروف',
  'Not saved': 'لم يُحفظ', 'Not allowed on the PC': 'غير مسموح به على الحاسوب', 'Tap again': 'المس مرة أخرى', 'Could not open it': 'تعذّر فتحه', 'Windows blocked the keys': 'منع Windows المفاتيح', 'No microphone found': 'لم يُعثر على ميكروفون', 'Waits over 30 seconds': 'الانتظار أكثر من 30 ثانية',
  'PC screen': 'شاشة أرقام الحاسوب', 'Tap a number to change it.': 'المس رقمًا لتعديله.', 'What to show': 'ماذا يعرض', 'Add a number': 'إضافة رقم', 'Style': 'الشكل', 'Turns red from': 'يصبح أحمر من', 'Turns red below': 'يصبح أحمر تحت', 'never': 'أبدًا', 'Remove': 'إزالة',
  'Ring': 'حلقة', 'Bar': 'شريط', 'Graph': 'رسم بياني', 'Big number': 'رقم كبير',
  'CPU load': 'حمل المعالج', 'CPU temperature': 'حرارة المعالج', 'RAM': 'الذاكرة RAM', 'GPU load': 'حمل كرت الشاشة', 'GPU temperature': 'حرارة كرت الشاشة', 'Graphics memory': 'ذاكرة كرت الشاشة', 'GPU power': 'طاقة كرت الشاشة', 'FPS in games': 'إطارات الألعاب FPS', 'Ping': 'زمن الاستجابة Ping',
  'Download speed': 'سرعة التنزيل', 'Upload speed': 'سرعة الرفع', 'Disk used': 'امتلاء القرص', 'Battery': 'البطارية', 'Claude, 5 hours': 'Claude، 5 ساعات', 'Claude, week': 'Claude، الأسبوع', 'Room temperature': 'حرارة الغرفة', 'Room humidity': 'رطوبة الغرفة', 'Room CO2': 'CO2 في الغرفة',
  'CPU temperature: run LibreHardwareMonitor on the PC with Options > Remote web server > Run.': 'حرارة المعالج: شغّل LibreHardwareMonitor على الحاسوب وفعّل Options > Remote web server > Run.',
  'FPS: run RivaTuner Statistics Server on the PC (it comes with MSI Afterburner).': 'إطارات الألعاب: شغّل RivaTuner Statistics Server على الحاسوب (يأتي مع MSI Afterburner).',
  'Claude usage comes from Claude Code: on the PC, right-click the moon next to the clock and switch on "Claude usage from Claude Code".': 'يأتي استخدام Claude من Claude Code: على الحاسوب، انقر بالزر الأيمن على رمز القمر بجانب الساعة وفعّل "Claude usage from Claude Code".'
});
var BDI = function (s) { return '⁨' + s + '⁩'; };
var P = [
  [/^(\d+:\d\d) (AM|PM)$/i, function (m) { return m[1] + ' ' + (m[2].toUpperCase() === 'AM' ? 'ص' : 'م'); }],
  [/^(\d+) h logged$/, function (m) { return m[1] + ' ساعة'; }],
  [/^(\d+) dBm$/, function (m) { return m[1] + ' dBm'; }],
  [/^(?:(\d+) d )?(\d+) h (\d+) min$/, function (m) { return (m[1] ? m[1] + ' يوم ' : '') + m[2] + ' ساعة ' + m[3] + ' دقيقة'; }],
  [/^Work (\d+:\d\d)$/, function (m) { return 'تركيز ' + m[1]; }],
  [/^Break (\d+:\d\d)$/, function (m) { return 'استراحة ' + m[1]; }],
  [/^(\d+) min ago$/, function (m) { return 'قبل ' + m[1] + ' دقيقة'; }],
  [/^(\d+) h ago$/, function (m) { return 'قبل ' + m[1] + ' ساعة'; }],
  [/^([\d.]+) days ago$/, function (m) { return 'قبل ' + m[1] + ' يوم'; }],
  [/^-([\d.]+) min$/, function (m) { return 'قبل ' + m[1] + ' دقيقة'; }],
  [/^-([\d.]+) (?:days|d)$/, function (m) { return 'قبل ' + m[1] + ' أيام'; }],
  [/^-([\d.]+) h$/, function (m) { return 'قبل ' + m[1] + ' ساعة'; }],
  [/^Connected to (.+) \((.+)\)$/, function (m) { return 'متصل بالشبكة ' + BDI(m[1]) + ' (' + BDI(m[2]) + ')'; }],
  [/^Connected to (.+)$/, function (m) { return 'متصل بـ ' + BDI(m[1]); }],
  [/^Show: (.+)$/, function (m) { return 'عرض: ' + tr(m[1]); }],
  [/^Light preset (\d)$/, function (m) { return 'إعداد الضوء ' + m[1]; }],
  [/^Show layer (\d)$/, function (m) { return 'عرض الطبقة ' + m[1]; }],
  [/^Layer (\d)$/, function (m) { return 'الطبقة ' + m[1]; }],
  [/^Empty button (\d+)$/, function (m) { return 'زر فارغ ' + m[1]; }],
  [/^Sleepy does not know the key (.+)\.$/, function (m) { return 'لا يعرف سليبي المفتاح ' + BDI(m[1]) + '.'; }],
  [/^Unknown (?:key|step): (.*)$/, function (m) { return 'غير معروف: ' + BDI(m[1]); }],
  [/^Failed \(code (-?\d+)\)$/, function (m) { return 'فشل الأمر (الرمز ' + BDI(m[1]) + ')'; }],
  [/^Saved (.+)$/, function (m) { return 'تم الحفظ ' + m[1]; }],
  [/^(\d+) h (\d+) min$/, function (m) { return m[1] + ' ساعة ' + m[2] + ' دقيقة'; }],
  [/^(\d+) hours$/, function (m) { return m[1] + ' ساعة'; }],
  [/^signal (\d) of 4$/, function (m) { return 'الإشارة ' + m[1] + ' من 4'; }],
  [/^CO2 above (\d+) ppm or heat above ([\d.]+) °C\. No beeps between bedtime and wake time\.$/, function (m) { return 'ثاني أكسيد الكربون فوق ' + BDI(m[1] + ' ppm') + ' أو الحرارة فوق ' + BDI(m[2] + ' °C') + '. لا صفير بين وقت النوم والاستيقاظ.'; }],
  [/^Fades up (\d+) min before wake time\.$/, function (m) { return 'يزداد تدريجيًا قبل ' + m[1] + ' دقيقة من وقت الاستيقاظ.'; }],
  [/^\w+ must be between ([\d.-]+) and ([\d.-]+)$/, function (m) { return 'يجب أن تكون القيمة بين ' + m[1] + ' و ' + m[2]; }],
  [/^Could not analyze: ([\s\S]*)\n\(Is this phone online, and is the key right\?\)$/, function (m) { return 'تعذّر التحليل: ' + m[1] + '\n(هل الهاتف متصل بالإنترنت والمفتاح صحيح؟)'; }],
  [/^Custom colour (\d+)$/, function (m) { return 'لون مخصص ' + m[1]; }],
  [/^Not a number: .*/, function () { return 'قيمة غير صالحة'; }]
];
function tr(s) {
  var m = /^(\s*)([\s\S]*?)(\s*)$/.exec(s), core = m[2]; if (!core) return s;
  var r = D[core];
  if (r === undefined) for (var i = 0; i < P.length; i++) { var mm = P[i][0].exec(core); if (mm) { r = P[i][1](mm); break; } }
  return r === undefined ? s : m[1] + r + m[3];
}
window.PVT = function (s, args) {
  var r = LANG === 'ar' ? tr(s) : s;
  if (args) for (var i = 0; i < args.length; i++) r = r.split('{' + i + '}').join(args[i]);
  return r;
};

/* ---------- DOM translation ---------- */
// names the user typed, song titles: never translated
function raw(n) { return !!(n.parentNode && n.parentNode.closest && n.parentNode.closest('[data-raw]')); }
function tnodes(root) {
  var out = [], w = document.createTreeWalker(root, NodeFilter.SHOW_TEXT, { acceptNode: function (n) { return /^(SCRIPT|STYLE|TITLE)$/.test(n.parentNode.nodeName) || raw(n) ? NodeFilter.FILTER_REJECT : NodeFilter.FILTER_ACCEPT; } });
  while (w.nextNode()) out.push(w.currentNode); return out;
}
function doNode(n) {
  if (LANG !== 'ar' || raw(n)) return;
  if (n.__ar !== undefined && n.nodeValue === n.__ar) return;
  var en = n.nodeValue, ar = tr(en);
  if (ar !== en) { n.__en = en; n.__ar = ar; n.nodeValue = ar; } else { delete n.__ar; }
}
var ATTR = ['placeholder', 'aria-label', 'title', 'label'];
function doAttrs(root) {
  [].forEach.call(root.querySelectorAll('[placeholder],[aria-label],[title],[label]'), function (e) {
    ATTR.forEach(function (a) {
      var v = e.getAttribute(a); if (v === null) return;
      var k = 'data-en-' + a, en = e.hasAttribute(k) ? e.getAttribute(k) : v;
      if (LANG === 'ar') { var ar = tr(en); if (ar !== en) { e.setAttribute(k, en); e.setAttribute(a, ar); } } else if (e.hasAttribute(k)) { e.setAttribute(a, e.getAttribute(k)); e.removeAttribute(k); }
    });
  });
}
var busy = false;
var obs = new MutationObserver(function (recs) {
  if (LANG !== 'ar' || busy) return;
  recs.forEach(function (r) {
    if (r.type === 'characterData') doNode(r.target);
    else [].forEach.call(r.addedNodes, function (a) { if (a.nodeType === 3) doNode(a); else if (a.nodeType === 1) { tnodes(a).forEach(doNode); doAttrs(a); } });
  });
});
obs.observe(document.body, { childList: true, characterData: true, subtree: true });

var css = 'html[lang=ar] body{font-family:"Segoe UI","Noto Sans Arabic","Noto Naskh Arabic",Tahoma,system-ui,sans-serif}' +
  'html[lang=ar] *{letter-spacing:0!important}' +
  'html[dir=rtl] .rd b,html[dir=rtl] #tabs button b,html[dir=rtl] .kv span:last-child,html[dir=rtl] .big{direction:ltr;unicode-bidi:isolate}' +
  'html[dir=rtl] input[type=range],html[dir=rtl] canvas,html[dir=rtl] #dkv,html[dir=rtl] #dkx{direction:ltr}' +
  'html[dir=rtl] #lon.on::after,html[dir=rtl] #ab.on::after,html[dir=rtl] #so.on::after,html[dir=rtl] #dk.on::after,html[dir=rtl] #ale.on::after,html[dir=rtl] #wl.on::after,html[dir=rtl] #aut.on::after,html[dir=rtl] #aq.on::after,html[dir=rtl] #ma.on::after,html[dir=rtl] #wy.on::after{transform:translateX(-24px)}' +
  'html[dir=rtl] .row u,html[dir=rtl] .stp{direction:ltr;unicode-bidi:isolate}#aio{unicode-bidi:plaintext}' +
  '#lang .seg{display:flex;gap:8px}#lang .seg button{flex:1}#lang .seg button[aria-pressed=true]{background:#5b9bd5;color:#05070c}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

/* ---------- language card (always bilingual, always visible at the top of Settings) ---------- */
var card = document.createElement('div'); card.className = 'c'; card.id = 'lang';
card.innerHTML = '<h2>Language · اللغة</h2><div class="seg"><button id="lang-en" aria-pressed="false">English</button><button id="lang-ar" aria-pressed="false">العربية</button></div>';
var pane = $('pane-settings'); pane.insertBefore(card, pane.firstChild);
if (window.PVIcon) PVIcon(card.querySelector('h2'), 'globe');
$('lang-en').lang = 'en'; $('lang-ar').lang = 'ar';

function setLang(l) {
  LANG = l === 'ar' ? 'ar' : 'en';
  try { localStorage.sleepyLang = LANG; } catch (e) {}
  var root = document.documentElement; root.lang = LANG; root.dir = LANG === 'ar' ? 'rtl' : 'ltr';
  busy = true;
  if (LANG === 'ar') { tnodes(document.body).forEach(doNode); }
  else { tnodes(document.body).forEach(function (n) { if (n.__en !== undefined && n.nodeValue === n.__ar) n.nodeValue = n.__en; delete n.__en; delete n.__ar; }); }
  doAttrs(document.body);
  busy = false;
  $('lang-en').setAttribute('aria-pressed', LANG === 'en' ? 'true' : 'false'); $('lang-ar').setAttribute('aria-pressed', LANG === 'ar' ? 'true' : 'false');
  if (window.draw) draw();
  if (window.loadInfo && !$('pane-settings').hidden) loadInfo();
  window.scrollTo(0, 0);
}
$('lang-en').onclick = function () { setLang('en'); }; $('lang-ar').onclick = function () { setLang('ar'); };
setLang(LANG);
})();

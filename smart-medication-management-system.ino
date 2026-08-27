#include <Adafruit_Fingerprint.h>
#include <ESP32Servo.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

// 1. تعريف الدبابيس
#define mySerial Serial2
const int servoPin = 13;
const int irSensorPin = 14; 
const int buzzerPin = 27;
const int wakeUpPin = 33; 

// دبابيس الأزرار (القديمة والجديدة)
#define BUTTON_MENU 25  
#define BUTTON_UP   26  
#define BUTTON_DOWN 32  // الزر الجديد الأول (للنقصان)
#define BUTTON_OK   23  // الزر الجديد الثاني (للتأكيد وإعادة التعبئة)

// 2. إعداد الحساسات
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);
Servo myServo;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

unsigned long lastActionTime = 0; 

// متغيرات العداد البرمجي والمنبه
int medCount = 10;       
int screenState = 0;     
int doseHour = 8;        // موعد الجرعة (الافتراضي الساعة 8)
int doseMinute = 0;      // موعد الجرعة (الافتراضي الدقيقة 0)

// متغيرات الساعة الحالية للجهاز
int currentHour = 0;
int currentMinute = 0;
int currentSecond = 0;
unsigned long lastClockUpdate = 0;

// متغيرات حالة المنبه
bool isAlarmActive = false;
unsigned long lastBuzzerMillis = 0;
bool buzzerState = false;

const char* ssid = "Galaxy A26 5G C21D";
const char* password = "12345678sss";

WebServer server(80);
Preferences preferences;
String scheduleJson = "[]";

const char* preferencesNamespace = "medicine";
const char* scheduleStorageKey = "schedule";

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en" dir="ltr">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Smart Medicine Dispenser</title>
  <style>
    :root {
      --page: #171848;
      --shell: #1f2a40;
      --surface: #202b42;
      --surface-2: #26334d;
      --line: #3b4861;
      --line-soft: #303d56;
      --text: #f8fafc;
      --muted: #a7b0c2;
      --muted-2: #7d8799;
      --blue: #8b5cf6;
      --blue-dark: #7c3aed;
      --blue-soft: rgba(168, 85, 247, 0.16);
      --accent: #ec4899;
      --accent-2: #a855f7;
      --accent-soft: rgba(236, 72, 153, 0.16);
      --danger: #f43f5e;
      --danger-dark: #be123c;
      --success: #22d3ee;
      --shadow: 0 26px 80px rgba(0, 0, 0, 0.42);
      --primary-gradient: linear-gradient(100deg, #a855f7 0%, #ec4899 58%, #f43f5e 100%);
    }

    * {
      box-sizing: border-box;
    }

    html {
      min-width: 320px;
    }

    body {
      margin: 0;
      min-height: 100vh;
      font-family: Arial, Helvetica, sans-serif;
      color: var(--text);
      background:
        linear-gradient(120deg, #171848 0%, #2c2a74 43%, #5b246d 68%, #8f174a 100%),
        var(--page);
      background-attachment: fixed;
    }

    .app {
      min-height: 100vh;
      display: flex;
      align-items: flex-start;
      justify-content: center;
      padding: 20px;
    }

    .shell {
      width: min(1180px, 100%);
      background: rgba(31, 42, 64, 0.94);
      border: 1px solid rgba(255, 255, 255, 0.10);
      border-radius: 8px;
      box-shadow: var(--shadow);
      overflow: hidden;
      backdrop-filter: blur(10px);
    }

    header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 16px;
      padding: 18px 20px;
      color: var(--text);
      background: rgba(31, 42, 64, 0.88);
      border-bottom: 1px solid var(--line-soft);
    }

    header h1 {
      margin: 0;
      font-size: clamp(21px, 4vw, 32px);
      font-weight: 800;
      letter-spacing: 0;
    }

    header p {
      margin: 4px 0 0;
      color: var(--muted);
      font-size: 14px;
    }

    main {
      padding: 20px;
    }

    .login {
      max-width: 460px;
      margin: 22px auto;
      display: grid;
      gap: 14px;
    }

    .panel {
      display: grid;
      gap: 18px;
    }

    .grid {
      display: grid;
      grid-template-columns: minmax(280px, 380px) minmax(0, 1fr);
      gap: 16px;
    }

    .card {
      border: 1px solid var(--line);
      border-radius: 8px;
      background: rgba(31, 42, 64, 0.94);
      padding: 16px;
      box-shadow: 0 14px 34px rgba(0, 0, 0, 0.20);
    }

    .card h2,
    .card h3 {
      margin: 0 0 14px;
      letter-spacing: 0;
      color: var(--text);
    }

    label {
      display: grid;
      gap: 7px;
      color: var(--muted);
      font-size: 14px;
      font-weight: 700;
    }

    input,
    select,
    button {
      width: 100%;
      min-height: 46px;
      border-radius: 6px;
      font-size: 16px;
      font-family: inherit;
    }

    input,
    select {
      border: 1px solid var(--line);
      padding: 11px 12px;
      color: var(--text);
      background: rgba(20, 29, 46, 0.96);
      outline: 0;
      transition: border-color 160ms ease, box-shadow 160ms ease;
    }

    input::placeholder {
      color: var(--muted-2);
    }

    input:focus,
    select:focus {
      border-color: var(--accent);
      box-shadow: 0 0 0 3px rgba(236, 72, 153, 0.16);
    }

    button {
      border: 0;
      padding: 11px 14px;
      color: #ffffff;
      background: var(--primary-gradient);
      font-weight: 700;
      cursor: pointer;
      transition: background 160ms ease, transform 160ms ease, box-shadow 160ms ease;
      box-shadow: 0 14px 26px rgba(236, 72, 153, 0.24);
    }

    button:hover {
      background: linear-gradient(100deg, #9333ea 0%, #db2777 58%, #e11d48 100%);
      transform: translateY(-1px);
    }

    .button-danger {
      background: var(--danger);
      box-shadow: 0 10px 20px rgba(239, 68, 68, 0.16);
    }

    .button-danger:hover {
      background: var(--danger-dark);
    }

    .button-secondary {
      color: var(--text);
      background: #263246;
      box-shadow: none;
    }

    .button-secondary:hover {
      background: #324159;
    }

    .logout {
      width: auto;
      min-width: 110px;
      background: rgba(255, 255, 255, 0.08);
      color: var(--text);
      border: 1px solid var(--line);
      box-shadow: none;
    }

    .logout:hover {
      background: rgba(255, 255, 255, 0.14);
    }

    .hidden {
      display: none;
    }

    .status {
      min-height: 22px;
      color: var(--danger);
      font-weight: 700;
    }

    table {
      width: 100%;
      border-collapse: collapse;
      overflow: hidden;
    }

    th,
    td {
      padding: 12px;
      text-align: left;
      border-bottom: 1px solid var(--line-soft);
      vertical-align: middle;
      white-space: nowrap;
    }

    th {
      color: var(--muted);
      background: var(--surface-2);
      font-size: 13px;
      text-transform: uppercase;
    }

    .table-wrap {
      width: 100%;
      overflow-x: auto;
      border: 1px solid var(--line);
      border-radius: 8px;
      background: rgba(20, 29, 46, 0.96);
      -webkit-overflow-scrolling: touch;
      scrollbar-color: var(--line) transparent;
    }

    .schedule-table {
      min-width: 600px;
      color: var(--text);
    }

    .schedule-table th {
      color: #b7c4d8;
      background: rgba(38, 51, 77, 0.98);
      letter-spacing: 0;
    }

    .schedule-table tbody tr:hover {
      background: rgba(236, 72, 153, 0.08);
    }

    .schedule-table td:last-child,
    .schedule-table th:last-child {
      width: 190px;
    }

    .action-row {
      display: flex;
      align-items: center;
      gap: 8px;
      flex-wrap: wrap;
    }

    .small-button {
      width: auto;
      min-height: 34px;
      padding: 7px 10px;
      font-size: 13px;
      box-shadow: none;
    }

    .form-actions {
      display: grid;
      grid-template-columns: 1fr auto;
      gap: 10px;
      align-items: center;
    }

    .form-actions button {
      width: auto;
    }

    .form-actions button:first-child {
      width: 100%;
    }

    .empty {
      color: var(--muted);
      padding: 16px 2px;
    }

    .patient-view {
      text-align: center;
      display: grid;
      gap: 18px;
    }

    .clock {
      font-size: clamp(48px, 12vw, 96px);
      line-height: 1;
      color: var(--accent);
      font-weight: 800;
      letter-spacing: 0;
    }

    .next-med {
      display: grid;
      gap: 6px;
      padding: 18px;
      border-radius: 8px;
      background: var(--blue-soft);
      border: 1px solid rgba(236, 72, 153, 0.28);
      font-size: clamp(20px, 5vw, 34px);
      font-weight: 800;
    }

    .next-med span {
      color: var(--muted);
      font-size: 16px;
      font-weight: 700;
    }

    .pill {
      display: inline-flex;
      align-items: center;
      justify-content: center;
      width: fit-content;
      min-height: 30px;
      padding: 5px 10px;
      border-radius: 999px;
      color: var(--success);
      background: rgba(34, 211, 238, 0.12);
      font-weight: 700;
    }

    .header-actions {
      display: flex;
      align-items: center;
      gap: 10px;
      flex-wrap: wrap;
    }

    .ghost-button,
    .quick-user {
      width: auto;
      min-width: 96px;
      border: 1px solid rgba(255, 255, 255, 0.72);
      color: #ffffff;
      background: transparent;
      box-shadow: none;
    }

    .ghost-button:hover,
    .quick-user:hover {
      color: var(--text);
      background: rgba(255, 255, 255, 0.12);
    }

    .login-card {
      display: grid;
      gap: 16px;
    }

    .section-title {
      display: grid;
      gap: 5px;
      margin-bottom: 12px;
    }

    .section-title h2,
    .section-title h3 {
      margin: 0;
    }

    .muted {
      color: var(--muted);
      font-size: 14px;
      line-height: 1.5;
    }

    .quick-users {
      display: grid;
      grid-template-columns: repeat(3, minmax(0, 1fr));
      gap: 8px;
    }

    .quick-user {
      width: 100%;
      min-width: 0;
      border-color: var(--line);
      color: var(--text);
      background: rgba(168, 85, 247, 0.16);
      font-size: 14px;
    }

    .dashboard-head {
      display: flex;
      align-items: flex-start;
      justify-content: space-between;
      gap: 18px;
      margin-bottom: 16px;
    }

    .dashboard-head h2 {
      margin: 0 0 6px;
      font-size: clamp(24px, 5vw, 38px);
      color: var(--text);
    }

    .stats {
      display: grid;
      grid-template-columns: repeat(2, minmax(120px, 1fr));
      gap: 10px;
      min-width: min(360px, 100%);
    }

    .stat {
      padding: 12px;
      border: 1px solid var(--line);
      border-radius: 8px;
      background: rgba(31, 42, 64, 0.82);
    }

    .stat strong {
      display: block;
      margin-top: 4px;
      color: var(--accent);
      font-size: 22px;
    }

    .patient-layout {
      display: grid;
      grid-template-columns: 1.1fr 0.9fr;
      gap: 18px;
      align-items: stretch;
    }

    html[dir="rtl"] body {
      font-family: Tahoma, Arial, Helvetica, sans-serif;
    }

    html[dir="rtl"] th,
    html[dir="rtl"] td {
      text-align: right;
    }

    @media (max-width: 760px) {
      .app {
        align-items: stretch;
        padding: 0;
      }

      .shell {
        min-height: 100vh;
        border: 0;
        border-radius: 0;
        box-shadow: none;
      }

      header {
        align-items: flex-start;
        flex-direction: column;
        gap: 14px;
        padding: 16px;
      }

      header h1 {
        font-size: 24px;
      }

      header p {
        font-size: 13px;
      }

      .header-actions {
        width: 100%;
      }

      .ghost-button {
        flex: 1;
      }

      .logout {
        width: 100%;
      }

      .grid {
        grid-template-columns: 1fr;
        gap: 12px;
      }

      .dashboard-head,
      .patient-layout {
        grid-template-columns: 1fr;
        flex-direction: column;
        gap: 12px;
      }

      .stats {
        width: 100%;
        min-width: 0;
        grid-template-columns: repeat(2, minmax(0, 1fr));
      }

      .quick-users {
        grid-template-columns: repeat(3, minmax(0, 1fr));
        gap: 6px;
      }

      .form-actions {
        grid-template-columns: 1fr;
      }

      .form-actions button {
        width: 100%;
      }

      main {
        padding: 12px;
      }

      .login {
        max-width: 100%;
        margin: 10px 0;
      }

      .panel,
      .patient-view {
        gap: 12px;
      }

      .card {
        padding: 14px;
      }

      .section-title {
        margin-bottom: 10px;
      }

      .schedule-table {
        min-width: 0;
      }

      .table-wrap {
        overflow-x: visible;
        border: 0;
        background: transparent;
      }

      .schedule-table,
      .schedule-table thead,
      .schedule-table tbody,
      .schedule-table tr,
      .schedule-table th,
      .schedule-table td {
        display: block;
        width: 100%;
      }

      .schedule-table thead {
        display: none;
      }

      .schedule-table tr {
        margin-bottom: 10px;
        padding: 10px;
        border: 1px solid var(--line);
        border-radius: 8px;
        background: rgba(20, 29, 46, 0.84);
      }

      .schedule-table td {
        display: flex;
        align-items: center;
        justify-content: space-between;
        gap: 12px;
        padding: 9px 2px;
        border-bottom: 1px solid var(--line-soft);
        white-space: normal;
        text-align: end;
        font-size: 14px;
      }

      .schedule-table td::before {
        content: attr(data-label);
        color: var(--muted);
        font-size: 12px;
        font-weight: 800;
        text-transform: uppercase;
        text-align: start;
      }

      .schedule-table td:last-child {
        width: 100%;
        border-bottom: 0;
        padding-bottom: 0;
      }

      .schedule-table td:last-child,
      .schedule-table th:last-child {
        width: 100%;
      }

      .action-row {
        width: 100%;
        justify-content: flex-end;
      }

      .small-button {
        flex: 1;
        min-height: 38px;
        padding: 8px 9px;
        font-size: 13px;
      }

      .clock {
        font-size: clamp(42px, 16vw, 72px);
      }

      .next-med {
        padding: 14px;
        font-size: clamp(18px, 7vw, 28px);
      }
    }
  </style>
</head>
<body>
  <div class="app">
    <section class="shell">
      <header>
        <div>
          <h1 data-i18n="appTitle">Smart Medicine Dispenser</h1>
          <p id="roleLabel" data-i18n="securePanel">Secure local control panel</p>
        </div>
        <div class="header-actions">
          <button id="langBtn" class="ghost-button" type="button">العربية</button>
          <button id="logoutBtn" class="logout hidden" type="button" data-i18n="logout">Logout</button>
        </div>
      </header>

      <main>
        <section id="loginScreen" class="login">
          <div class="card login-card">
            <div class="section-title">
              <h2 data-i18n="loginTitle">Welcome back</h2>
              <p class="muted" data-i18n="loginHelp">Choose a demo account or enter your credentials.</p>
            </div>
            <div class="quick-users">
              <button class="quick-user" type="button" data-user="doc">Doctor</button>
              <button class="quick-user" type="button" data-user="care">Caregiver</button>
              <button class="quick-user" type="button" data-user="pat">Patient</button>
            </div>
            <form id="loginForm" class="panel">
              <label>
                <span data-i18n="username">Username</span>
                <input id="username" autocomplete="username" placeholder="doc, care, or pat">
              </label>
              <label>
                <span data-i18n="password">Password</span>
                <input id="password" type="password" autocomplete="current-password" placeholder="123">
              </label>
              <button id="loginBtn" type="submit" data-i18n="login">Login</button>
            </form>
            <div id="loginStatus" class="status" role="alert"></div>
          </div>
        </section>

        <section id="workspace" class="hidden">
          <div class="dashboard-head">
            <div>
              <h2 id="dashboardTitle">Dashboard</h2>
              <p id="dashboardSubtitle" class="muted">Manage the daily medication schedule.</p>
            </div>
            <div class="stats">
              <div class="stat">
                <span data-i18n="totalMeds">Total medicines</span>
                <strong id="totalMeds">0</strong>
              </div>
              <div class="stat">
                <span data-i18n="nextDose">Next dose</span>
                <strong id="nextDose">--:--</strong>
              </div>
            </div>
          </div>

          <section id="doctorDashboard" class="panel hidden">
            <div class="grid">
              <div class="card">
                <div class="section-title">
                  <h3 data-i18n="addMedicine">Add medicine</h3>
                  <p class="muted" data-i18n="doctorHelp">Create a simple schedule saved in this browser.</p>
                </div>
                <form id="medForm" class="panel">
                  <label>
                    <span data-i18n="medicineName">Medication name</span>
                    <input id="medName" required placeholder="Example: Vitamin D">
                  </label>
                  <label>
                    <span data-i18n="time">Time</span>
                    <input id="medTime" type="time" required>
                  </label>
                  <label>
                    <span data-i18n="compartment">Compartment</span>
                    <select id="medCompartment" required>
                      <option value="1">1</option>
                      <option value="2">2</option>
                      <option value="3">3</option>
                      <option value="4">4</option>
                    </select>
                  </label>
                  <div class="form-actions">
                    <button id="saveMedicineBtn" type="submit" data-i18n="saveMedicine">Save medicine</button>
                    <button id="cancelEditBtn" class="button-secondary hidden" type="button" data-i18n="cancelEdit">Cancel</button>
                  </div>
                </form>
              </div>

              <div class="card">
                <div class="section-title">
                  <h3 data-i18n="todaySchedule">Today schedule</h3>
                  <p class="muted" data-i18n="doctorControl">Doctor has full add and delete control.</p>
                </div>
                <div id="doctorList" class="schedule-list"></div>
              </div>
            </div>
          </section>

          <section id="caregiverDashboard" class="panel hidden">
            <div class="card">
              <div class="section-title">
                <h3 data-i18n="caregiverView">Caregiver view</h3>
                <p class="pill" data-i18n="readOnly">Read only</p>
              </div>
              <div id="caregiverList" class="schedule-list"></div>
            </div>
          </section>

          <section id="patientDashboard" class="patient-view hidden">
            <div class="patient-layout">
              <div class="card">
                <div class="section-title">
                  <h3 data-i18n="currentTime">Current time</h3>
                  <p class="muted" data-i18n="patientHelp">Keep this screen open for browser reminders.</p>
                </div>
                <div id="clock" class="clock">--:--:--</div>
              </div>
              <div class="card">
                <div id="nextMedicine" class="next-med">
                  <span data-i18n="nextScheduled">Next Scheduled Medicine</span>
                  <strong data-i18n="noMedicine">No medicine scheduled</strong>
                </div>
              </div>
            </div>
            <div class="card">
              <div class="section-title">
                <h3 data-i18n="todaySchedule">Today schedule</h3>
              </div>
              <div id="patientList" class="schedule-list"></div>
            </div>
          </section>
        </section>
      </main>
    </section>
  </div>

  <script>
    const users = {
      doc: { username: "doc", password: "123", role: "doctor" },
      care: { username: "care", password: "123", role: "caregiver" },
      pat: { username: "pat", password: "123", role: "patient" }
    };

    const apiScheduleUrl = "/api/schedule";
    const languageKey = "smartMedicineLanguage";
    const state = {
      role: "",
      lang: localStorage.getItem(languageKey) === "ar" ? "ar" : "en",
      lastAlertKey: "",
      editingId: null,
      schedule: []
    };

    const text = {
      en: {
        appTitle: "Smart Medicine Dispenser",
        securePanel: "Secure local control panel",
        logout: "Logout",
        loginTitle: "Welcome back",
        loginHelp: "Choose a demo account or enter your credentials.",
        username: "Username",
        password: "Password",
        login: "Login",
        totalMeds: "Total medicines",
        nextDose: "Next dose",
        addMedicine: "Add medicine",
        doctorHelp: "Create a shared schedule saved on the ESP32.",
        medicineName: "Medication name",
        time: "Time",
        compartment: "Compartment",
        saveMedicine: "Save medicine",
        todaySchedule: "Today schedule",
        doctorControl: "Doctor has full add and delete control.",
        caregiverView: "Caregiver view",
        readOnly: "Read only",
        currentTime: "Current time",
        patientHelp: "Keep this screen open for browser reminders.",
        nextScheduled: "Next Scheduled Medicine",
        noMedicine: "No medicine scheduled",
        simulate: "Simulate Fingerprint / Take Medicine",
        doctor: "Doctor",
        caregiver: "Caregiver",
        patient: "Patient",
        doctorTitle: "Doctor Dashboard",
        caregiverTitle: "Caregiver Dashboard",
        patientTitle: "Patient Dashboard",
        doctorSubtitle: "Add medicines and review the full schedule.",
        caregiverSubtitle: "Monitor the schedule without changing it.",
        patientSubtitle: "Simple view for the next medicine and reminders.",
        invalidLogin: "Invalid username or password.",
        emptySchedule: "No medicines scheduled yet.",
        name: "Name",
        actions: "Actions",
        edit: "Edit",
        delete: "Delete",
        updateMedicine: "Update medicine",
        cancelEdit: "Cancel",
        at: "at",
        comp: "Compartment",
        nextText: "{name} at {time} - Compartment {comp}",
        alertTitle: "Time for: ",
        successLog: "Fingerprint accepted. Medicine taken.",
        exampleMed: "Example: Vitamin D",
        roleAccess: "{role} access",
        langButton: "العربية"
      },
      ar: {
        appTitle: "موزع الدواء الذكي",
        securePanel: "لوحة تحكم محلية وآمنة",
        logout: "تسجيل الخروج",
        loginTitle: "أهلا بك",
        loginHelp: "اختر حسابا تجريبيا أو أدخل بيانات الدخول.",
        username: "اسم المستخدم",
        password: "كلمة المرور",
        login: "دخول",
        totalMeds: "عدد الأدوية",
        nextDose: "الجرعة القادمة",
        addMedicine: "إضافة دواء",
        doctorHelp: "أنشئ جدولا بسيطا محفوظا داخل هذا المتصفح.",
        medicineName: "اسم الدواء",
        time: "الوقت",
        compartment: "الحجرة",
        saveMedicine: "حفظ الدواء",
        todaySchedule: "جدول اليوم",
        doctorControl: "الطبيب يملك صلاحية الإضافة والحذف.",
        caregiverView: "واجهة المرافق",
        readOnly: "عرض فقط",
        currentTime: "الوقت الحالي",
        patientHelp: "اترك هذه الشاشة مفتوحة لتلقي تنبيهات المتصفح.",
        nextScheduled: "الدواء القادم",
        noMedicine: "لا يوجد دواء مجدول",
        simulate: "محاكاة البصمة / أخذ الدواء",
        doctor: "طبيب",
        caregiver: "مرافق",
        patient: "مريض",
        doctorTitle: "لوحة الطبيب",
        caregiverTitle: "لوحة المرافق",
        patientTitle: "لوحة المريض",
        doctorSubtitle: "إضافة الأدوية ومراجعة الجدول بالكامل.",
        caregiverSubtitle: "متابعة الجدول بدون تعديل.",
        patientSubtitle: "واجهة بسيطة للدواء القادم والتنبيهات.",
        invalidLogin: "اسم المستخدم أو كلمة المرور غير صحيحة.",
        emptySchedule: "لا توجد أدوية مجدولة بعد.",
        name: "الاسم",
        actions: "الإجراءات",
        edit: "تعديل",
        delete: "حذف",
        updateMedicine: "تحديث الدواء",
        cancelEdit: "إلغاء",
        at: "في",
        comp: "الحجرة",
        nextText: "{name} في {time} - الحجرة {comp}",
        alertTitle: "حان وقت: ",
        successLog: "تم قبول البصمة. تم أخذ الدواء.",
        exampleMed: "مثال: فيتامين D",
        roleAccess: "صلاحية {role}",
        langButton: "English"
      }
    };

    const screens = {
      login: document.getElementById("loginScreen"),
      workspace: document.getElementById("workspace"),
      doctor: document.getElementById("doctorDashboard"),
      caregiver: document.getElementById("caregiverDashboard"),
      patient: document.getElementById("patientDashboard")
    };

    const els = {
      roleLabel: document.getElementById("roleLabel"),
      logoutBtn: document.getElementById("logoutBtn"),
      langBtn: document.getElementById("langBtn"),
      loginForm: document.getElementById("loginForm"),
      loginStatus: document.getElementById("loginStatus"),
      username: document.getElementById("username"),
      password: document.getElementById("password"),
      dashboardTitle: document.getElementById("dashboardTitle"),
      dashboardSubtitle: document.getElementById("dashboardSubtitle"),
      totalMeds: document.getElementById("totalMeds"),
      nextDose: document.getElementById("nextDose"),
      medForm: document.getElementById("medForm"),
      medName: document.getElementById("medName"),
      medTime: document.getElementById("medTime"),
      medCompartment: document.getElementById("medCompartment"),
      saveMedicineBtn: document.getElementById("saveMedicineBtn"),
      cancelEditBtn: document.getElementById("cancelEditBtn"),
      doctorList: document.getElementById("doctorList"),
      caregiverList: document.getElementById("caregiverList"),
      patientList: document.getElementById("patientList"),
      clock: document.getElementById("clock"),
      nextMedicine: document.getElementById("nextMedicine")
    };

    function t(key) {
      return text[state.lang][key] || text.en[key] || key;
    }

    function loadSchedule() {
      return Array.isArray(state.schedule) ? state.schedule : [];
    }

    async function fetchSchedule() {
      try {
        const response = await fetch(apiScheduleUrl, { cache: "no-store" });
        if (!response.ok) throw new Error("Could not load schedule");
        const schedule = await response.json();
        state.schedule = Array.isArray(schedule) ? schedule : [];
      } catch (error) {
        console.error(error);
        state.schedule = [];
      }
      render();
    }

    async function saveSchedule(schedule) {
      const response = await fetch(apiScheduleUrl, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(schedule)
      });

      if (!response.ok) {
        throw new Error("Could not save schedule");
      }

      const savedSchedule = await response.json();
      state.schedule = Array.isArray(savedSchedule) ? savedSchedule : schedule;
      render();
      return state.schedule;
    }

    function sortedSchedule() {
      return loadSchedule().sort((a, b) => String(a.time || "").localeCompare(String(b.time || "")));
    }

    function applyLanguage() {
      document.documentElement.lang = state.lang;
      document.documentElement.dir = state.lang === "ar" ? "rtl" : "ltr";
      document.querySelectorAll("[data-i18n]").forEach(element => {
        element.textContent = t(element.dataset.i18n);
      });

      els.langBtn.textContent = t("langButton");
      els.medName.placeholder = t("exampleMed");
      document.querySelector('[data-user="doc"]').textContent = t("doctor");
      document.querySelector('[data-user="care"]').textContent = t("caregiver");
      document.querySelector('[data-user="pat"]').textContent = t("patient");

      if (state.role) {
        els.roleLabel.textContent = t("roleAccess").replace("{role}", t(state.role));
        els.dashboardTitle.textContent = t(state.role + "Title");
        els.dashboardSubtitle.textContent = t(state.role + "Subtitle");
      } else {
        els.roleLabel.textContent = t("securePanel");
      }
      render();
    }

    function showOnly(role) {
      screens.login.classList.toggle("hidden", Boolean(role));
      screens.workspace.classList.toggle("hidden", !role);
      screens.doctor.classList.toggle("hidden", role !== "doctor");
      screens.caregiver.classList.toggle("hidden", role !== "caregiver");
      screens.patient.classList.toggle("hidden", role !== "patient");
      els.logoutBtn.classList.toggle("hidden", !role);
    }

    function showDashboard(role) {
      state.role = role;
      showOnly(role);
      els.loginStatus.textContent = "";
      els.roleLabel.textContent = t("roleAccess").replace("{role}", t(role));
      els.dashboardTitle.textContent = t(role + "Title");
      els.dashboardSubtitle.textContent = t(role + "Subtitle");
      render();
    }

    function logout() {
      state.role = "";
      showOnly("");
      els.password.value = "";
      els.roleLabel.textContent = t("securePanel");
    }

    function getNextMedicine() {
      const schedule = sortedSchedule();
      if (!schedule.length) return null;

      const now = new Date();
      const current = String(now.getHours()).padStart(2, "0") + ":" + String(now.getMinutes()).padStart(2, "0");
      return schedule.find(item => item.time >= current) || schedule[0];
    }

    function addCell(row, value, tagName = "td", label = "") {
      const cell = document.createElement(tagName);
      cell.textContent = value;
      if (label) cell.dataset.label = label;
      row.appendChild(cell);
      return cell;
    }

    function makeActionButton(label, className, action, id) {
      const button = document.createElement("button");
      button.className = "small-button " + className;
      button.type = "button";
      button.dataset.action = action;
      button.dataset.id = id;
      button.textContent = label;
      return button;
    }

    function renderSchedule(target, canEdit) {
      const schedule = sortedSchedule();
      target.replaceChildren();
      if (schedule.length === 0) {
        const empty = document.createElement("p");
        empty.className = "empty";
        empty.textContent = t("emptySchedule");
        target.appendChild(empty);
        return;
      }

      const wrap = document.createElement("div");
      wrap.className = "table-wrap";

      const table = document.createElement("table");
      table.className = "schedule-table";

      const thead = document.createElement("thead");
      const headRow = document.createElement("tr");
      addCell(headRow, t("time"), "th");
      addCell(headRow, t("name"), "th");
      addCell(headRow, t("compartment"), "th");
      if (canEdit) addCell(headRow, t("actions"), "th");
      thead.appendChild(headRow);

      const tbody = document.createElement("tbody");
      schedule.forEach(item => {
        const row = document.createElement("tr");
        if (String(item.id) === String(state.editingId)) {
          row.style.background = "rgba(236, 72, 153, 0.12)";
        }
        addCell(row, item.time, "td", t("time"));
        addCell(row, item.name, "td", t("name"));
        addCell(row, t("comp") + " " + item.compartment, "td", t("compartment"));

        if (canEdit) {
          const actionCell = document.createElement("td");
          actionCell.dataset.label = t("actions");
          const actionRow = document.createElement("div");
          actionRow.className = "action-row";
          actionRow.appendChild(makeActionButton(t("edit"), "button-secondary", "edit", item.id));
          actionRow.appendChild(makeActionButton(t("delete"), "button-danger", "delete", item.id));
          actionCell.appendChild(actionRow);
          row.appendChild(actionCell);
        }

        tbody.appendChild(row);
      });

      table.append(thead, tbody);
      wrap.appendChild(table);
      target.appendChild(wrap);
    }

    function renderSummary() {
      const schedule = sortedSchedule();
      const next = getNextMedicine();
      els.totalMeds.textContent = schedule.length;
      els.nextDose.textContent = next ? next.time : "--:--";
    }

    function renderPatient() {
      const now = new Date();
      const next = getNextMedicine();
      els.clock.textContent = now.toLocaleTimeString([], { hour12: false });

      els.nextMedicine.replaceChildren();
      const label = document.createElement("span");
      label.textContent = t("nextScheduled");
      const value = document.createElement("strong");
      value.textContent = next
        ? t("nextText").replace("{name}", next.name).replace("{time}", next.time).replace("{comp}", next.compartment)
        : t("noMedicine");
      els.nextMedicine.append(label, value);
    }

    function renderEditState() {
      const isEditing = state.editingId !== null;
      els.saveMedicineBtn.textContent = isEditing ? t("updateMedicine") : t("saveMedicine");
      els.cancelEditBtn.classList.toggle("hidden", !isEditing);
    }

    function render() {
      renderSummary();
      renderSchedule(els.doctorList, true);
      renderSchedule(els.caregiverList, false);
      renderSchedule(els.patientList, false);
      renderPatient();
      renderEditState();
    }

    async function deleteMedicine(id) {
      await saveSchedule(loadSchedule().filter(item => String(item.id) !== String(id)));
      if (String(state.editingId) === String(id)) {
        clearEditMode();
      }
      render();
    }

    function startEditMedicine(id) {
      const item = loadSchedule().find(record => String(record.id) === String(id));
      if (!item) return;

      state.editingId = item.id;
      els.medName.value = item.name;
      els.medTime.value = item.time;
      els.medCompartment.value = item.compartment;
      render();
      els.medName.focus();
      els.medForm.scrollIntoView({ behavior: "smooth", block: "center" });
    }

    function clearEditMode() {
      state.editingId = null;
      els.medForm.reset();
      renderEditState();
    }

    function login(username, password) {
      const user = users[username];
      if (!user || user.password !== password) {
        els.loginStatus.textContent = t("invalidLogin");
        return;
      }
      showDashboard(user.role);
    }

    function checkScheduleAlerts() {
      const now = new Date();
      const current = String(now.getHours()).padStart(2, "0") + ":" + String(now.getMinutes()).padStart(2, "0");
      const alertKey = now.toDateString() + " " + current;
      if (state.lastAlertKey === alertKey) return;

      const due = loadSchedule().filter(item => item.time === current);
      if (due.length) {
        state.lastAlertKey = alertKey;
        alert(t("alertTitle") + due.map(item => item.name + " (" + t("comp") + " " + item.compartment + ")").join(", "));
      }
    }

    els.loginForm.addEventListener("submit", event => {
      event.preventDefault();
      login(els.username.value.trim(), els.password.value);
    });

    document.querySelectorAll(".quick-user").forEach(button => {
      button.addEventListener("click", () => {
        const user = users[button.dataset.user];
        els.username.value = user.username;
        els.password.value = user.password;
        login(user.username, user.password);
      });
    });

    els.logoutBtn.addEventListener("click", logout);

    els.langBtn.addEventListener("click", () => {
      state.lang = state.lang === "en" ? "ar" : "en";
      localStorage.setItem(languageKey, state.lang);
      applyLanguage();
    });

    els.medForm.addEventListener("submit", async event => {
      event.preventDefault();
      const medicine = {
        id: state.editingId || Date.now(),
        name: els.medName.value.trim(),
        time: els.medTime.value,
        compartment: els.medCompartment.value
      };

      if (!medicine.name) {
        els.medName.focus();
        return;
      }

      const schedule = state.editingId === null
        ? [...loadSchedule(), medicine]
        : loadSchedule().map(item => String(item.id) === String(state.editingId) ? medicine : item);

      els.saveMedicineBtn.disabled = true;
      try {
        await saveSchedule(schedule);
        event.target.reset();
        state.editingId = null;
        render();
      } catch (error) {
        console.error(error);
        alert("Could not save schedule on ESP32.");
      }
      els.saveMedicineBtn.disabled = false;
    });

    els.doctorList.addEventListener("click", async event => {
      const action = event.target.dataset.action;
      const id = event.target.dataset.id;
      if (action === "edit") startEditMedicine(id);
      if (action === "delete") {
        try {
          await deleteMedicine(id);
        } catch (error) {
          console.error(error);
          alert("Could not delete schedule from ESP32.");
        }
      }
    });

    els.cancelEditBtn.addEventListener("click", clearEditMode);

    setInterval(() => {
      renderPatient();
      checkScheduleAlerts();
    }, 1000);

    setInterval(() => {
      if (state.editingId === null) {
        fetchSchedule();
      }
    }, 10000);

    applyLanguage();
    fetchSchedule();
  </script>
</body>
</html>
)rawliteral";

// دالة لجلب وقت اللابتوب لحظة الرفع
void syncWithLaptopTime() {
  String compileTime = String(__TIME__); 
  currentHour = compileTime.substring(0, 2).toInt();
  currentMinute = compileTime.substring(3, 5).toInt();
  currentSecond = compileTime.substring(6, 8).toInt();
}

// دالة تحديث الساعة ومقارنتها بالمنبه
void updateInternalClock() {
  if (millis() - lastClockUpdate >= 1000) {
    lastClockUpdate = millis();
    currentSecond++;
    if (currentSecond >= 60) {
      currentSecond = 0;
      currentMinute++;
      if (currentMinute >= 60) {
        currentMinute = 0;
        currentHour++;
        if (currentHour >= 24) {
          currentHour = 0;
        }
      }
      
      // فحص موعد الدواء
      if (currentHour == doseHour && currentMinute == doseMinute && medCount > 0) {
        isAlarmActive = true; 
      }
    }
  }
}

// دالة إطلاق إنذار البيزو
void handleAlarmBuzzer() {
  if (isAlarmActive) {
    if (millis() - lastBuzzerMillis > 300) { 
      lastBuzzerMillis = millis();
      buzzerState = !buzzerState;
      digitalWrite(buzzerPin, buzzerState ? HIGH : LOW);
    }
  } else {
    digitalWrite(buzzerPin, LOW);
  }
}

// --- [ دوال العرض والنغمات ] ---

void showIdleScreen() {
  display.ssd1306_command(SSD1306_DISPLAYON);
  display.clearDisplay();
  display.setTextColor(WHITE);
  
  if (isAlarmActive) {
    display.setTextSize(2);
    display.setCursor(10, 5);
    display.println("!!! TIME !!!");
    display.drawFastHLine(0, 25, 128, WHITE);
    display.setTextSize(1);
    display.setCursor(0, 35);
    display.println("Take Medicine Now");
    display.setTextSize(2);
    display.setCursor(0, 48);
    display.println("SCAN FINGER");
  } 
  else {
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print("TIME: ");
    if(currentHour < 10) display.print("0");
    display.print(currentHour); display.print(":");
    if(currentMinute < 10) display.print("0");
    display.print(currentMinute); display.print(":");
    if(currentSecond < 10) display.print("0");
    display.println(currentSecond);

    display.setCursor(0, 12);
    display.print("Dose: ");
    if(doseHour < 10) display.print("0");
    display.print(doseHour); display.print(":");
    if(doseMinute < 10) display.print("0");
    display.print(doseMinute);
    display.print("  Qty: "); display.println(medCount);
    
    display.drawFastHLine(0, 22, 128, WHITE);
    
    display.setTextSize(2);
    display.setCursor(0, 35);
    if (medCount <= 0) {
      display.println("EMPTY!!");
    } else {
      display.println("SCAN FINGER");
    }
  }
  display.display();
}

void displayResult(String title, String msg) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 5);
  display.println(title);
  display.drawFastHLine(0, 20, 128, WHITE);
  display.setTextSize(2);
  display.setCursor(0, 30);
  display.println(msg);
  display.display();
}

void playSuccessTone() {
  digitalWrite(buzzerPin, HIGH); delay(100);
  digitalWrite(buzzerPin, LOW);  delay(50);
  digitalWrite(buzzerPin, HIGH); delay(200);
  digitalWrite(buzzerPin, LOW);
}

void playErrorTone() {
  for(int i=0; i<3; i++) {
    digitalWrite(buzzerPin, HIGH); delay(150);
    digitalWrite(buzzerPin, LOW);  delay(100);
  }
}

int getFingerprintID() {
  uint8_t p = finger.getImage();
  if (p == FINGERPRINT_NOFINGER) return -1;
  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return -2;
  p = finger.fingerFastSearch();
  if (p == FINGERPRINT_NOTFOUND) return 0;
  if (p != FINGERPRINT_OK) return -2; 
  return finger.fingerID; 
}

// --- [ دالة الإعداد - Setup ] ---

void setup() {
  Serial.begin(115200);
  pinMode(irSensorPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(wakeUpPin, INPUT_PULLDOWN);

  // تفعيل مقاومات الرفع الداخلية للأزرار الأربعة
  pinMode(BUTTON_MENU, INPUT_PULLUP);
  pinMode(BUTTON_UP, INPUT_PULLUP);
  pinMode(BUTTON_DOWN, INPUT_PULLUP);
  pinMode(BUTTON_OK, INPUT_PULLUP);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  finger.begin(57600);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  unsigned long wifiStartTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStartTime < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Web server IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi connection failed. Hardware logic will continue running.");
  }

  preferences.begin(preferencesNamespace, false);
  scheduleJson = preferences.getString(scheduleStorageKey, "[]");

  server.on("/", []() {
    server.send_P(200, "text/html", index_html);
  });
  server.on("/api/schedule", HTTP_GET, []() {
    server.send(200, "application/json", scheduleJson);
  });
  server.on("/api/schedule", HTTP_POST, []() {
    String body = server.arg("plain");
    body.trim();

    if (!body.startsWith("[") || !body.endsWith("]")) {
      server.send(400, "application/json", "{\"error\":\"Schedule must be a JSON array\"}");
      return;
    }

    if (body.length() > 3500) {
      server.send(413, "application/json", "{\"error\":\"Schedule is too large\"}");
      return;
    }

    scheduleJson = body;
    preferences.putString(scheduleStorageKey, scheduleJson);
    server.send(200, "application/json", scheduleJson);
  });
  server.begin();
  Serial.println("HTTP server started.");

  syncWithLaptopTime();

  myServo.setPeriodHertz(50);
  myServo.attach(servoPin, 500, 2400);
  myServo.writeMicroseconds(1500); 
  delay(500);
  myServo.detach();

  showIdleScreen();
  lastActionTime = millis(); 
  lastClockUpdate = millis();
}

// --- [ حلقة العمل - Loop ] ---

void loop() {
  server.handleClient();
  updateInternalClock(); 
  handleAlarmBuzzer();   
  
  // فحص زر القائمة (MENU)
  if (digitalRead(BUTTON_MENU) == LOW && !isAlarmActive) {
    delay(250); // تأخير بسيط لمنع الارتداد (Debounce)
    lastActionTime = millis();
    screenState++;
    if (screenState > 2) screenState = 0; 
  }

  // --- [ الشاشة 0: وضع الانتظار ] ---
  if (screenState == 0) {
    
    // فحص زر (OK/REFILL) في الشاشة الرئيسية لإعادة تعبئة الدواء
    if (digitalRead(BUTTON_OK) == LOW && !isAlarmActive) {
      delay(250);
      medCount = 10; // إعادة التعبئة لـ 10 حبات
      displayResult("REFILLED!", "Qty = 10");
      playSuccessTone();
      delay(1000);
      showIdleScreen();
    }

    int result = -1;
    if (medCount > 0) {
      result = getFingerprintID();
    }
    
    if (result > 0) {
      isAlarmActive = false; 
      digitalWrite(buzzerPin, LOW);
      
      lastActionTime = millis(); 
      playSuccessTone();
      displayResult("MATCHED!", "Opening...");
      
      myServo.attach(servoPin);
      myServo.writeMicroseconds(1550); 
      delay(1000); 
      myServo.writeMicroseconds(1500); 
      
      displayResult("OPEN", "Pass Object...");

      while (digitalRead(irSensorPin) == HIGH) {
        server.handleClient();
        updateInternalClock(); 
        delay(10); 
        lastActionTime = millis(); 
      }

      displayResult("DETECTED", "Closing...");
      digitalWrite(buzzerPin, HIGH);
      myServo.writeMicroseconds(1450); 
      delay(1000); 
      digitalWrite(buzzerPin, LOW); 
      myServo.writeMicroseconds(1500); 
      myServo.detach();
      
      medCount--; 
      showIdleScreen();
      lastActionTime = millis();
    } 
    else if (result == 0) {
      lastActionTime = millis();
      displayResult("ERROR!", "Unknown Finger");
      playErrorTone();
      delay(1000);
      showIdleScreen();
    }
  } 
  
  // --- [ الشاشة 1: ضبط الساعة ] ---
  else if (screenState == 1) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 5);
    display.println("SET DOSE HOUR");
    display.drawFastHLine(0, 20, 128, WHITE);
    display.setTextSize(3);
    display.setCursor(30, 30);
    if(doseHour < 10) display.print("0");
    display.print(doseHour); display.println(":--");
    display.display();

    // زر الزيادة
    if (digitalRead(BUTTON_UP) == LOW) {
      delay(200);
      lastActionTime = millis();
      doseHour++;
      if (doseHour > 23) doseHour = 0;
    }
    // زر النقصان
    if (digitalRead(BUTTON_DOWN) == LOW) {
      delay(200);
      lastActionTime = millis();
      doseHour--;
      if (doseHour < 0) doseHour = 23;
    }
    // زر التأكيد (الخروج للشاشة الرئيسية)
    if (digitalRead(BUTTON_OK) == LOW) {
      delay(200);
      screenState = 0;
      showIdleScreen();
    }
  } 
  
  // --- [ الشاشة 2: ضبط الدقائق ] ---
  else if (screenState == 2) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 5);
    display.println("SET DOSE MIN");
    display.drawFastHLine(0, 20, 128, WHITE);
    display.setTextSize(3);
    display.setCursor(30, 30);
    display.print("--:");
    if(doseMinute < 10) display.print("0");
    display.println(doseMinute);
    display.display();

    // زر الزيادة
    if (digitalRead(BUTTON_UP) == LOW) {
      delay(200);
      lastActionTime = millis();
      doseMinute++; 
      if (doseMinute > 59) doseMinute = 0;
    }
    // زر النقصان
    if (digitalRead(BUTTON_DOWN) == LOW) {
      delay(200);
      lastActionTime = millis();
      doseMinute--;
      if (doseMinute < 0) doseMinute = 59;
    }
    // زر التأكيد (الخروج للشاشة الرئيسية)
    if (digitalRead(BUTTON_OK) == LOW) {
      delay(200);
      screenState = 0;
      showIdleScreen();
    }
  }
  
  // تحديث الشاشة الرئيسية دورياً
  if (screenState == 0 && millis() % 500 < 50) {
    showIdleScreen();
  }

  delay(20);
}

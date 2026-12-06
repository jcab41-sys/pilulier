/* =====================================================================
   PILULIER AUTOMATIQUE  –  ESP32-S3 SuperMini
   7 jours x 3 prises (matin, midi, soir) = 21 cases + case 0 fermée
   ---------------------------------------------------------------------
   Carte Arduino : « ESP32S3 Dev Module » (cœur ESP32 version 3.x)
     USB CDC On Boot : Enabled   ·   Partition : Default 4MB with spiffs
   Bibliothèques à installer (gestionnaire de bibliothèques) :
     - « Adafruit ST7735 and ST7789 Library » (+ « Adafruit GFX Library »)
     - « U8g2_for_Adafruit_GFX » (olikraus) : accents à l'écran
   (WiFi, WebServer, Preferences, ESPmDNS, ArduinoOTA, HTTPClient et
    ESP_I2S sont fournis avec l'ESP32.)

   BRANCHEMENT
     Moteur 24BYJ48 via ULN2803 : IN1->1  IN2->2  IN3->4  IN4->7
         (broches 1B..4B du ULN2803 ; 1C..4C vers les 4 bobines ;
          fil commun du moteur et broche 10 « COM » du ULN2803 sur +5V ;
          broche 9 du ULN2803 sur GND)
     Écran TFT 1,8" ST7735 : SCL->12  SDA->11  CS->5  DC->6  RES->3
                             BL->43 (TX)  VCC->3V3  GND->GND
     Touche TTP223 : OUT->9  VCC->3V3  GND->GND
     Ampli MAX98357A : BCLK->10  LRC->13  DIN->44 (RX)  VIN->5V  GND->GND
     Batterie (mesure) : + de la 18650 -> 100 kΩ -> broche 8 -> 100 kΩ -> GND

   FONCTIONNEMENT
     - L'heure vient d'Internet (Wi-Fi). Sans Wi-Fi, la page de réglage
       règle l'heure avec celle du téléphone.
     - À chaque horaire, le carrousel amène la bonne case sous l'ouverture,
       l'écran affiche les médicaments et ça sonne jusqu'à ce qu'on
       touche la touche « Pris ».
     - Appui long (2 s) sur la touche : ouvre la prochaine prise en avance.
     - Page web : http://pilulier.local  (ou l'adresse IP affichée)
     - Premier démarrage : se connecter au Wi-Fi « Pilulier-Config »
       puis ouvrir http://192.168.4.1
     - Mise à jour sans fil (OTA) : mot de passe « pilulier »
   ===================================================================== */

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <HTTPUpdate.h>
#include <ESP_I2S.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <time.h>
#include "driver/gpio.h"
#include "esp_system.h"
#include "page.h"
#include "voix.h"
#include <NimBLEDevice.h>
#include <sys/time.h>

// ------------------------------- Broches -------------------------------
#define PIN_M1      1
#define PIN_M2      2
#define PIN_M3      4
#define PIN_M4      7
#define PIN_TFT_CS  5
#define PIN_TFT_DC  6
#define PIN_TFT_RST 3
#define PIN_TFT_BL  43
#define PIN_SCK     12
#define PIN_MOSI    11
#define PIN_TOUCHE  9
// Niveau de la touche au repos. Module TTP223 d'origine : BAS au repos, HAUT quand on
// touche (la LED s'allume). Si la pastille A du module est soudée, c'est l'inverse :
// cocher « Touche inversée » dans la page web (Réglages).
int niveauReposTouche = LOW;
#define PIN_BAT     8
#define PIN_I2S_BCLK 10
#define PIN_I2S_LRC  13
#define PIN_I2S_DIN  44

#define NB_CASES    22          // 0 = fermée, 1..21 = 7 jours x 3 prises
#define NB_PRISES   3
#define TZ_PARIS    "CET-1CEST,M3.5.0,M10.5.0/3"
#define OTA_MDP     "pilulier"
// Version du programme. À augmenter à chaque nouvelle version publiée sur GitHub.
#define FW_VERSION  "1.5.3"
// Fichier qui annonce la dernière version (dépôt GitHub public du projet)
#define URL_VERSION "https://raw.githubusercontent.com/jcab41-sys/pilulier/main/release/version.json"

// ------------------------------- Objets --------------------------------
Adafruit_ST7735 tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
GFXcanvas16 cv(160, 128);
U8G2_FOR_ADAFRUIT_GFX u8f;
WebServer serveur(80);
Preferences prefs;
I2SClass i2s;

// ------------------------------ Réglages -------------------------------
String wifiNom, wifiMdp;
String nomPrise[NB_PRISES]   = {"Matin", "Midi", "Soir"};
String heurePrise[NB_PRISES] = {"08:00", "12:00", "19:00"};
bool   actifPrise[NB_PRISES] = {true, true, true};
String medsPrise[NB_PRISES];          // médicaments habituels de chaque prise (1 par ligne)
String medsCase[NB_CASES];            // médicaments en plus dans une case précise
int    pasParTour   = 4096;           // demi-pas pour un tour du carrousel (à calibrer)
bool   sensInverse  = false;
int    decalage0    = 0;              // réglage fin de la case 0 (en demi-pas)
int    vitesseUs    = 1600;           // durée d'un demi-pas (plus grand = plus lent, plus de force)
int    luminosite   = 200;            // 0..255
int    volume       = 60;             // 0..100
int    rappelMin    = 30;             // au bout de combien de minutes c'est un oubli
String ntfySujet;                     // notification sur téléphone (appli ntfy), vide = aucune
uint8_t typeEcran   = 0;              // 0 = INITR_BLACKTAB, 1 = GREENTAB, 2 = REDTAB
bool   retourne     = false;

// -------------------------------- État ---------------------------------
long   posPas    = 0;        // position actuelle en demi-pas depuis la butée
int    caseOuv   = 0;        // case sous l'ouverture
bool   origineOk = false;
uint8_t phase    = 0;
enum Mode { REPOS, ALERTE, PRIS, OUBLI, REMPLISSAGE };

// --- modes de prise : quelles prises sont actives ---
//  0 = matin + midi + soir, 1 = matin + soir, 2 = matin, 3 = midi, 4 = soir, 5 = arrêt
const bool MODES[6][3] = {{1,1,1},{1,0,1},{1,0,0},{0,1,0},{0,0,1},{0,0,0}};

// --- présence : le téléphone (appli Pilulier) émet un signal Bluetooth ---
#define UUID_TEL "6f1e0001-5049-4c55-4c49-455200000001"
bool     presenceActive = true;
int      seuilRssi      = -80;     // plus proche de 0 = il faut être plus près
volatile uint32_t vuLe  = 0;       // dernière fois qu'on a vu le téléphone (millis)
volatile int      rssiTel = -127;
bool     presentAvant   = false;
uint32_t absentDepuis   = 0;
uint32_t relanceJusqua  = 0;       // message « Tu viens d'arriver » affiché jusqu'à…
int      relanceId      = 0;       // augmente à chaque relance (l'appli la lit pour parler)
Mode   mode = REPOS;
int    priseAlerte = -1, caseAlerte = -1;
time_t debutAlerte = 0, dernierBip = 0;
bool   ntfyEnvoye = false;
int    dernierJourDeclenche[NB_PRISES] = {-1, -1, -1};
uint32_t prisLe[NB_CASES];   // heure de prise (0 = pas pris)
bool   modeAP = false;
volatile bool enMouvement = false;     // le carrousel tourne : la page reste joignable
int    caseRemplissage = 1;
int    pasRemplissage = 0;      // 0 = seulement les prises choisies, 1 = toutes, 2 = une sur 2, 3 = une sur 3
String message = "";
uint32_t messageJusqua = 0;

// déclarations anticipées (fonctions utilisées avant leur définition)
void dessinerMessagePlein(const String &l1, const String &l2);
void allerCase(int c);
void bobines(bool on);

const char *JOURS[7] = {"Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi", "Dimanche"};

// ======================================================================
//  Outils
// ======================================================================
bool heureValide() { return time(nullptr) > 1700000000; }

int jourSemaine(const struct tm &t) { return (t.tm_wday + 6) % 7; }   // 0 = lundi

int numeroCase(int jour, int prise) { return 1 + jour * 3 + prise; }

// ----- remplissage : quelle case présenter ensuite -----
bool caseUtile(int c) {
  if (c <= 0 || c >= NB_CASES) return false;
  if (pasRemplissage != 0) return true;
  if (!actifPrise[0] && !actifPrise[1] && !actifPrise[2]) return true;   // mode pause : toutes
  return actifPrise[(c - 1) % 3];
}
// renvoie la case suivante (dir = +1) ou précédente (dir = -1), ou 0 si on sort du carrousel
int caseRemplissageVoisine(int c, int dir) {
  if (pasRemplissage >= 1) { c += dir * pasRemplissage; return (c >= 1 && c < NB_CASES) ? c : 0; }
  do { c += dir; } while (c >= 1 && c < NB_CASES && !caseUtile(c));
  return (c >= 1 && c < NB_CASES) ? c : 0;
}
int premiereCaseRemplissage() { return pasRemplissage >= 1 ? 1 : caseRemplissageVoisine(0, 1); }
int nbCasesRemplissage(int jusqua) {      // rang de la case dans le remplissage
  int n = 0;
  for (int c = premiereCaseRemplissage(); c && c <= jusqua; c = caseRemplissageVoisine(c, 1)) n++;
  return n;
}

String nomCase(int c) {
  if (c <= 0 || c >= NB_CASES) return "Case fermée";
  return String(JOURS[(c - 1) / 3]) + " " + nomPrise[(c - 1) % 3];
}

int minutesDe(const String &hhmm) {
  int h = hhmm.substring(0, 2).toInt(), m = hhmm.substring(3, 5).toInt();
  return h * 60 + m;
}

String deuxChiffres(int v) { return (v < 10 ? "0" : "") + String(v); }

// liste des médicaments de la case (habituels + en plus)
String medsDeLaCase(int c) {
  if (c <= 0 || c >= NB_CASES) return "";
  String s = medsPrise[(c - 1) % 3];
  s.trim();
  String plus = medsCase[c]; plus.trim();
  if (plus.length()) {
    if (s.length()) s += "\n";
    // marque « + » devant chaque ligne ajoutée
    int d = 0;
    while (d < (int)plus.length()) {
      int f = plus.indexOf('\n', d); if (f < 0) f = plus.length();
      String l = plus.substring(d, f); l.trim();
      if (l.length()) s += "+ " + l + "\n";
      d = f + 1;
    }
    s.trim();
  }
  return s;
}

void afficherMessage(const String &m) { message = m; messageJusqua = millis() + 2500; }

// ======================================================================
//  Sauvegarde
// ======================================================================
void chargerReglages() {
  prefs.begin("pilulier", true);
  wifiNom = prefs.getString("wnom", "");
  wifiMdp = prefs.getString("wmdp", "");
  for (int p = 0; p < NB_PRISES; p++) {
    nomPrise[p]   = prefs.getString(("pn" + String(p)).c_str(), nomPrise[p]);
    heurePrise[p] = prefs.getString(("ph" + String(p)).c_str(), heurePrise[p]);
    actifPrise[p] = prefs.getBool(("pa" + String(p)).c_str(), true);
    medsPrise[p]  = prefs.getString(("pm" + String(p)).c_str(), "");
  }
  for (int c = 1; c < NB_CASES; c++) medsCase[c] = prefs.getString(("c" + String(c)).c_str(), "");
  pasParTour  = prefs.getInt("ppt", 4096);
  sensInverse = prefs.getBool("sens", false);
  decalage0   = prefs.getInt("dec0", 0);
  vitesseUs   = prefs.getInt("vit", 1600);
  luminosite  = prefs.getInt("lum", 200);
  volume      = prefs.getInt("vol", 60);
  rappelMin   = prefs.getInt("rap", 30);
  ntfySujet   = prefs.getString("ntfy", "");
  typeEcran   = prefs.getUChar("ecr", 0);
  retourne    = prefs.getBool("ret", false);
  niveauReposTouche = prefs.getBool("tinv", false) ? HIGH : LOW;
  pinMode(PIN_TOUCHE, niveauReposTouche ? INPUT_PULLUP : INPUT_PULLDOWN);
  presenceActive = prefs.getBool("pres", true);
  pasRemplissage = prefs.getInt("pasR", 0);
  seuilRssi   = prefs.getInt("seuil", -80);
  prefs.getBytes("pris", prisLe, sizeof(prisLe));
  prefs.end();
}

void sauverPris() {
  prefs.begin("pilulier", false);
  prefs.putBytes("pris", prisLe, sizeof(prisLe));
  prefs.end();
}

// ======================================================================
//  Moteur (ULN2803, demi-pas)
// ======================================================================
const uint8_t SEQ[8][4] = {
  {1,0,0,0},{1,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,1,1},{0,0,0,1},{1,0,0,1}};
const uint8_t PINS_M[4] = {PIN_M1, PIN_M2, PIN_M3, PIN_M4};

void bobines(bool on) {
  for (int i = 0; i < 4; i++) digitalWrite(PINS_M[i], on ? SEQ[phase][i] : 0);
}

// un demi-pas : +1 = vers les cases suivantes, -1 = vers la butée
void unPas(int sens) {
  int s = sensInverse ? -sens : sens;
  phase = (phase + (s > 0 ? 1 : 7)) & 7;
  bobines(true);
  delayMicroseconds(vitesseUs);
}

void deplacer(long pas) {
  enMouvement = true;
  int sens = pas > 0 ? 1 : -1;
  for (long i = 0; i < labs(pas); i++) {
    unPas(sens);
    if ((i & 63) == 0) { yield(); ArduinoOTA.handle(); serveur.handleClient(); }
  }
  posPas += pas;
  bobines(false);          // on coupe le courant : pas de chauffe, le réducteur tient la position
  enMouvement = false;
}

long pasDeLaCase(int c) { return (long)c * pasParTour / NB_CASES + decalage0; }

// retour contre la butée (le moteur « claque » quelques instants : c'est normal)
void origine() {
  dessinerMessagePlein("Mise en place", "du carrousel...");
  long marge = pasParTour + pasParTour / 10;
  int vit = vitesseUs; vitesseUs = max(vitesseUs, 1800);
  enMouvement = true;
  for (long i = 0; i < marge; i++) { unPas(-1); if ((i & 63) == 0) { yield(); serveur.handleClient(); } }
  enMouvement = false;
  vitesseUs = vit;
  bobines(false);
  posPas = 0; origineOk = true; caseOuv = -1;
  allerCase(0);
}

void allerCase(int c) {
  c = constrain(c, 0, NB_CASES - 1);
  if (!origineOk) { origineOk = true; posPas = 0; }
  long cible = pasDeLaCase(c);
  // Le réducteur du moteur et le coupleur ont du jeu : selon le sens d'arrivée,
  // la case s'arrête un peu avant ou un peu après. On arrive donc TOUJOURS
  // dans le même sens (en avançant) : si la case est derrière, on recule plus
  // loin puis on revient en avançant.
  const long JEU = 150;                       // ~13° de recul supplémentaire
  if (cible < posPas) {
    if (cible - JEU <= 0) {
      // trop près de la butée : on recule jusqu'à la butée (= remise à zéro)
      int vit = vitesseUs; vitesseUs = max(vitesseUs, 1800);
      deplacer(-posPas - 80);                 // 80 demi-pas d'appui contre la butée
      vitesseUs = vit;
      posPas = 0;
    } else deplacer(cible - JEU - posPas);
  }
  deplacer(cible - posPas);
  caseOuv = c;
}

// ======================================================================
//  Son (MAX98357A)
// ======================================================================
// envoie du silence à l'ampli (sinon il peut répéter le dernier morceau de son)
void silence() {
  static int16_t zero[256] = {0};
  for (int i = 0; i < 4; i++) i2s.write((uint8_t *)zero, sizeof(zero));
}

void bip(int freq, int ms) {
  if (volume <= 0) { delay(ms); return; }
  const int fe = 16000;
  static int16_t buf[256];
  int total = fe * ms / 1000, n = 0;
  float amp = 32000.0f * volume / 100.0f;
  while (n < total) {
    int k = min(256, total - n);
    for (int i = 0; i < k; i++) {
      float t = (float)(n + i) / fe;
      float env = 1.0f;
      if (n + i < 160) env = (n + i) / 160.0f;                       // pas de « clic »
      if (total - (n + i) < 160) env = (total - (n + i)) / 160.0f;
      buf[i] = (int16_t)(amp * env * sinf(2 * PI * freq * t));
    }
    i2s.write((uint8_t *)buf, k * 2);
    n += k;
  }
}

// joue une phrase enregistrée (voix.h)
void parler(const int8_t *v, uint32_t n) {
  if (volume <= 0) return;
  static int16_t buf[256];
  int gain = 256 * volume / 100;                 // 8 bits -> 16 bits, réglé par le volume
  for (uint32_t i = 0; i < n; ) {
    int k = min((uint32_t)256, n - i);
    for (int j = 0; j < k; j++) buf[j] = (int16_t)((int8_t)pgm_read_byte(v + i + j) * gain);
    i2s.write((uint8_t *)buf, k * 2);
    i += k;
  }
  silence();
}
void direHeure()   { bip(880, 120); silence(); delay(60); bip(1175, 160); silence(); delay(250); parler(VOIX_HEURE, VOIX_HEURE_N); }
void direArrivee() { bip(1175, 120); silence(); delay(250); parler(VOIX_ARRIVE, VOIX_ARRIVE_N); }
void direBravo()   { parler(VOIX_BRAVO, VOIX_BRAVO_N); }

void melodieAlerte() { bip(880, 180); silence(); delay(80); bip(1175, 180); silence(); delay(80); bip(1568, 300); silence(); }
void bipOk()         { bip(1320, 80); silence(); delay(40); bip(1760, 120); silence(); }

// ======================================================================
//  Écran
// ======================================================================
#define C_FOND   0x0000
#define C_TEXTE  0xFFFF
#define C_GRIS   0x8410
#define C_VERT   0x07E0
#define C_ORANGE 0xFD20
#define C_ROUGE  0xF800
#define C_BLEU   0x3D9F

bool blPwm = false;
void lumiere(int v) {
  if (blPwm) ledcWrite(PIN_TFT_BL, v);
  else digitalWrite(PIN_TFT_BL, v > 0 ? HIGH : LOW);    // secours : allumé à fond
}

// Même séquence que le lecteur RFID (même écran, mêmes broches)
void initEcran() {
  static bool premier = true;
  if (premier) {
    premier = false;
    // la broche 43 est aussi le TX de l'UART0 : on la libère avant de s'en servir
    Serial0.end();
    gpio_reset_pin((gpio_num_t)PIN_TFT_BL);
    blPwm = ledcAttach(PIN_TFT_BL, 5000, 8);
    if (!blPwm) pinMode(PIN_TFT_BL, OUTPUT);
    lumiere(0);                                         // éteint pendant l'initialisation
    SPI.begin(PIN_SCK, -1, PIN_MOSI);
  }
  uint8_t t = typeEcran == 1 ? INITR_GREENTAB : typeEcran == 2 ? INITR_REDTAB : INITR_BLACKTAB;
  tft.initR(t);
  tft.setSPISpeed(27000000);
  tft.setRotation(retourne ? 3 : 1);
  tft.fillScreen(C_FOND);
  u8f.begin(cv);
  u8f.setFontMode(1);
  u8f.setFontDirection(0);
  lumiere(luminosite);
}

// test de démarrage : 3 bandes rouge / vert / bleu pendant 1 s
void testEcran() {
  tft.fillRect(0, 0, 160, 43, 0xF800);
  tft.fillRect(0, 43, 160, 42, 0x07E0);
  tft.fillRect(0, 85, 160, 43, 0x001F);
  delay(1000);
}

void texte(int x, int y, const String &s, const uint8_t *police, uint16_t coul) {
  u8f.setFont(police);
  u8f.setForegroundColor(coul);
  u8f.setCursor(x, y);
  u8f.print(s);
}
int largeur(const String &s, const uint8_t *police) { u8f.setFont(police); return u8f.getUTF8Width(s.c_str()); }

uint32_t appuiDepuis = 0;
uint32_t basculesTouche = 0;     // nombre de changements du signal de la touche (diagnostic)        // touche tenue depuis (millis), 0 = relâchée
const uint32_t DUREE_APPUI_LONG = 1500;
void envoyer() {
  // touche vue par le pilulier : gros point vert en haut à droite de l'écran
  if (appuiDepuis) { cv.fillCircle(150, 28, 7, 0x07E0); cv.drawCircle(150, 28, 8, 0xFFFF); }
  // barre de progression de l'appui long, par-dessus tout le reste
  if (appuiDepuis && millis() - appuiDepuis > 150) {
    uint32_t d = millis() - appuiDepuis; if (d > DUREE_APPUI_LONG) d = DUREE_APPUI_LONG;
    cv.fillRect(0, 112, 160, 16, 0x0000);
    cv.drawRect(4, 115, 152, 10, 0xFFFF);
    cv.fillRect(6, 117, (148 * d) / DUREE_APPUI_LONG, 6, d >= DUREE_APPUI_LONG ? 0x07E0 : 0xFD20);
  }
  tft.drawRGBBitmap(0, 0, cv.getBuffer(), 160, 128);
}

void dessinerMessagePlein(const String &l1, const String &l2) {
  cv.fillScreen(C_FOND);
  texte((160 - largeur(l1, u8g2_font_helvB12_tf)) / 2, 58, l1, u8g2_font_helvB12_tf, C_TEXTE);
  texte((160 - largeur(l2, u8g2_font_helvR10_tf)) / 2, 80, l2, u8g2_font_helvR10_tf, C_GRIS);
  envoyer();
}

// petite icône batterie
float tensionBatterie() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_BAT);
  return mv / 8.0f * 2.0f / 1000.0f;     // pont diviseur 100k / 100k
}
// accu absent (ou interrupteur coupé côté mesure) : la mesure tombe vers 0
bool accuPresent() { return tensionBatterie() > 2.5f; }

// ----- l'accu est-il en charge ? -----
// Pas de fil pour le savoir : on regarde la tension. Quand on branche le chargeur,
// elle monte d'un coup (et continue de monter) ; quand on le débranche, elle redescend.
bool  enCharge = false;
float vCharge[25];                 // une mesure toutes les 5 s (2 minutes)
int   nCharge = 0;
void suivreCharge() {
  static uint32_t t = 0;
  if (millis() - t < 5000) return;
  t = millis();
  float v = 0; for (int i = 0; i < 4; i++) v += tensionBatterie(); v /= 4;
  if (v < 2.5f) { enCharge = false; nCharge = 0; return; }     // pas d'accu
  for (int i = 24; i > 0; i--) vCharge[i] = vCharge[i - 1];
  vCharge[0] = v; if (nCharge < 25) nCharge++;
  if (enMouvement) return;                                        // le moteur fait baisser la tension
  if (nCharge > 6) {                                              // 30 s
    float d = v - vCharge[6];
    if (d >= 0.05f) enCharge = true;                              // chargeur branché
    if (d <= -0.05f) enCharge = false;                            // chargeur débranché
  }
  if (nCharge >= 25) {                                            // 2 min
    float d = v - vCharge[24];
    if (d >= 0.015f) enCharge = true;
    if (d <= -0.012f) enCharge = false;
  }
}

void eclair(int x, int y, uint16_t c) {                          // petit éclair 7 x 11
  cv.fillTriangle(x + 4, y, x, y + 6, x + 4, y + 6, c);
  cv.fillTriangle(x + 3, y + 5, x + 7, y + 5, x + 2, y + 11, c);
}

void iconeBatterie(int x, int y) {
  float v = tensionBatterie();
  if (enCharge && v > 2.5f) eclair(x - 10, y - 2, C_TEXTE);
  if (v <= 2.5f) {                               // pas d'accu : petite prise secteur
    cv.drawRect(x + 2, y, 8, 6, C_GRIS);
    cv.drawFastVLine(x + 4, y - 3, 3, C_GRIS); cv.drawFastVLine(x + 8, y - 3, 3, C_GRIS);
    cv.drawFastVLine(x + 6, y + 6, 3, C_GRIS);
    return;
  }
  int pc = constrain((int)((v - 3.3f) / (4.15f - 3.3f) * 100), 0, 100);
  uint16_t c = pc > 40 ? C_VERT : pc > 15 ? C_ORANGE : C_ROUGE;
  cv.drawRect(x, y, 16, 8, C_GRIS);
  cv.fillRect(x + 16, y + 2, 2, 4, C_GRIS);
  cv.fillRect(x + 2, y + 2, 12 * pc / 100, 4, c);
}

// affiche la liste (une ligne par médicament), au plus nbMax lignes
void listeMeds(const String &meds, int y, int nbMax, uint16_t coul) {
  int d = 0, n = 0;
  if (!meds.length()) { texte(6, y, "(rien de noté)", u8g2_font_helvR08_tf, C_GRIS); return; }
  while (d < (int)meds.length() && n < nbMax) {
    int f = meds.indexOf('\n', d); if (f < 0) f = meds.length();
    String l = meds.substring(d, f); l.trim();
    if (l.length()) {
      while (largeur("· " + l, u8g2_font_helvR10_tf) > 152 && l.length() > 3) l.remove(l.length() - 1);
      texte(4, y, "· " + l, u8g2_font_helvR10_tf, coul);
      y += 14; n++;
    }
    d = f + 1;
  }
}

// prochaine prise : renvoie le numéro de prise et l'écart en minutes
int prochainePrise(const struct tm &t, int &jourOut, int &minutes) {
  int maint = t.tm_hour * 60 + t.tm_min, best = -1, bestEcart = 100000, bestJour = 0;
  for (int dj = 0; dj < 8; dj++)
    for (int p = 0; p < NB_PRISES; p++) {
      if (!actifPrise[p]) continue;
      int e = dj * 1440 + minutesDe(heurePrise[p]) - maint;
      if (dj == 0 && e <= 0) continue;
      if (e < bestEcart) { bestEcart = e; best = p; bestJour = (jourSemaine(t) + dj) % 7; }
    }
  jourOut = bestJour; minutes = bestEcart;
  return best;
}

void dessinerEcran() {
  cv.fillScreen(C_FOND);
  struct tm t;
  bool ok = heureValide() && getLocalTime(&t, 10);

  // bandeau du haut : jour + heure + batterie
  cv.fillRect(0, 0, 160, 18, 0x18E3);
  if (ok) {
    texte(4, 13, JOURS[jourSemaine(t)], u8g2_font_helvB10_tf, C_TEXTE);
    String h = deuxChiffres(t.tm_hour) + ":" + deuxChiffres(t.tm_min);
    texte(112 - largeur(h, u8g2_font_helvB10_tf) / 2 - 4, 13, h, u8g2_font_helvB10_tf, C_TEXTE);
  } else texte(4, 13, modeAP ? "Wi-Fi : Pilulier-Config" : "Heure inconnue", u8g2_font_helvR08_tf, C_ORANGE);
  iconeBatterie(139, 5);

  if (millis() < messageJusqua) {
    texte((160 - largeur(message, u8g2_font_helvB12_tf)) / 2, 72, message, u8g2_font_helvB12_tf, C_VERT);
    envoyer(); return;
  }

  if (mode == REMPLISSAGE) {
    texte(4, 34, "Remplissage " + String(nbCasesRemplissage(caseRemplissage)) + "/" + String(nbCasesRemplissage(NB_CASES)), u8g2_font_helvB10_tf, C_BLEU);
    texte(4, 50, nomCase(caseRemplissage), u8g2_font_helvB12_tf, C_TEXTE);
    listeMeds(medsDeLaCase(caseRemplissage), 66, 4, C_TEXTE);
    texte(4, 124, "Touche = case suivante", u8g2_font_helvR08_tf, C_GRIS);
    envoyer(); return;
  }

  if ((mode == ALERTE || mode == OUBLI) && millis() < relanceJusqua) {
    bool cl = (millis() / 400) % 2;
    cv.fillRect(0, 20, 160, 36, cl ? C_ORANGE : C_VERT);
    texte((160 - largeur("Tu viens d'arriver !", u8g2_font_helvB12_tf)) / 2, 36, "Tu viens d'arriver !", u8g2_font_helvB12_tf, C_TEXTE);
    texte((160 - largeur("Prends ton médicament", u8g2_font_helvB10_tf)) / 2, 51, "Prends ton médicament", u8g2_font_helvB10_tf, C_TEXTE);
    texte(4, 72, nomCase(caseAlerte), u8g2_font_helvB10_tf, C_TEXTE);
    listeMeds(medsDeLaCase(caseAlerte), 88, 2, C_TEXTE);
    texte(4, 124, "Touche = j'ai pris", u8g2_font_helvB08_tf, C_VERT);
    envoyer(); return;
  }

  if (mode == ALERTE || mode == OUBLI) {
    bool cl = (millis() / 500) % 2;
    uint16_t c = mode == ALERTE ? (cl ? C_ORANGE : C_ROUGE) : C_ROUGE;
    cv.fillRect(0, 20, 160, 20, c);
    String titre = mode == ALERTE ? "C'est l'heure !" : "Prise oubliée";
    texte((160 - largeur(titre, u8g2_font_helvB12_tf)) / 2, 35, titre, u8g2_font_helvB12_tf, C_TEXTE);
    texte(4, 56, nomCase(caseAlerte), u8g2_font_helvB10_tf, C_TEXTE);
    if (priseAlerte >= 0) {
      String h = heurePrise[priseAlerte];
      texte(156 - largeur(h, u8g2_font_helvR08_tf), 56, h, u8g2_font_helvR08_tf, C_GRIS);
    }
    listeMeds(medsDeLaCase(caseAlerte), 72, 3, C_TEXTE);
    texte(4, 124, "Touche = j'ai pris", u8g2_font_helvB08_tf, C_VERT);
    envoyer(); return;
  }

  // REPOS ou PRIS
  if (mode == PRIS && caseAlerte > 0) {
    texte(4, 34, "Pris : " + nomCase(caseAlerte), u8g2_font_helvB10_tf, C_VERT);
  } else if (caseOuv > 0) {
    texte(4, 34, "Ouvert : " + nomCase(caseOuv), u8g2_font_helvR08_tf, C_GRIS);
  }
  if (ok) {
    int j, ecart; int p = prochainePrise(t, j, ecart);
    if (p >= 0) {
      texte(4, 52, "Prochaine : " + nomPrise[p] + " " + heurePrise[p], u8g2_font_helvB10_tf, C_BLEU);
      if (j != jourSemaine(t)) texte(4, 64, String("(") + JOURS[j] + ")", u8g2_font_helvR08_tf, C_GRIS);
      listeMeds(medsDeLaCase(numeroCase(j, p)), j != jourSemaine(t) ? 80 : 70, 3, C_TEXTE);
    } else texte(4, 52, "Aucun horaire actif", u8g2_font_helvR10_tf, C_GRIS);
  }
  if (WiFi.isConnected()) texte(4, 124, WiFi.localIP().toString(), u8g2_font_helvR08_tf, C_GRIS);
  envoyer();
}

// ======================================================================
//  Accu vide : on protège l'accu (le pilulier ne passe plus par la
//  protection du TP4056). Si l'accu reste entre 2,5 et 3,2 V pendant
//  2 minutes, on éteint tout et on revérifie toutes les 10 minutes
//  (s'il recharge sur le secteur, le pilulier repart tout seul).
// ======================================================================
// Gardé pendant le sommeil : sert à savoir si l'accu remonte (= chargeur branché)
RTC_DATA_ATTR float voltAvantSommeil = 0;
RTC_DATA_ATTR int   nbBrownout = 0;

void dormir(const char *l1, const char *l2, bool afficher) {
  voltAvantSommeil = tensionBatterie();
  if (afficher) { dessinerMessagePlein(l1, l2); delay(3000); }
  for (int i = 0; i < 4; i++) { pinMode(PINS_M[i], OUTPUT); digitalWrite(PINS_M[i], LOW); }
  if (afficher) lumiere(0);
  esp_sleep_enable_timer_wakeup(2ULL * 60 * 1000000);             // revérifie toutes les 2 min
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_TOUCHE, !niveauReposTouche);         // ou si on touche la touche
  esp_deep_sleep_start();
}

// Tout au début du démarrage, AVANT l'écran, le moteur et le Wi-Fi (ce qui tire du courant).
// - réveil après « accu vide » : on ne repart que si l'accu remonte (chargeur branché)
//   ou si on a touché la touche ;
// - 3 redémarrages de suite par manque de tension : on s'endort au lieu de boucler.
void verifierAccuAuDemarrage() {
  analogSetPinAttenuation(PIN_BAT, ADC_11db);
  esp_reset_reason_t r = esp_reset_reason();
  if (r == ESP_RST_BROWNOUT) nbBrownout++;
  else if (r != ESP_RST_DEEPSLEEP) nbBrownout = 0;
  delay(50);
  float v = tensionBatterie(); delay(200); float v2 = tensionBatterie();
  bool stable = fabsf(v - v2) < 0.08f;
  bool accuBas = stable && v > 2.5f && v < 3.3f;

  if (r == ESP_RST_DEEPSLEEP) {
    bool touche = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
    bool remonte = v > voltAvantSommeil + 0.04f;          // il charge
    if (!touche && accuBas && !remonte) dormir("", "", false);
    nbBrownout = 0;
    return;
  }
  if (nbBrownout >= 3) { nbBrownout = 0; dormir("", "", false); }
}

void surveillerAccu() {
  static uint32_t t = 0; static int bas = 0; static float vPrec = 0;
  if (millis() - t < 30000) return;
  t = millis();
  float v = tensionBatterie();
  delay(200);
  float v2 = tensionBatterie();
  // sans accu, le TP4056 fait « osciller » sa sortie batterie : on ne compte
  // que des mesures stables (vrai accu qui se vide lentement)
  bool stable = fabsf(v - v2) < 0.08f;
  bool charge = vPrec > 0 && v > vPrec + 0.02f;       // l'accu remonte : le chargeur est branché
  vPrec = v;
  if (stable && !charge && v > 2.5f && v < 3.2f) bas++; else bas = 0;
  if (bas == 1) notifier("Pilulier : accu presque vide", "Branche le chargeur USB-C");
  if (bas >= 4) { bobines(false); dormir("Accu vide", "branche le chargeur", true); }
}

// ======================================================================
//  Notification téléphone (appli « ntfy », gratuite)
// ======================================================================
void notifier(const String &titre, const String &txt) {
  if (!ntfySujet.length() || !WiFi.isConnected()) return;
  WiFiClientSecure cli; cli.setInsecure();
  HTTPClient http;
  if (http.begin(cli, "https://ntfy.sh/" + ntfySujet)) {
    http.addHeader("Title", titre);
    http.addHeader("Tags", "pill");
    http.POST(txt);
    http.end();
  }
}

// ======================================================================
//  Prises
// ======================================================================
void declencher(int p, const struct tm &t, bool sonner) {
  int c = numeroCase(jourSemaine(t), p);
  priseAlerte = p; caseAlerte = c;
  dernierJourDeclenche[p] = t.tm_yday;
  dessinerMessagePlein(nomCase(c), "ouverture...");
  allerCase(c);
  mode = ALERTE; debutAlerte = time(nullptr); dernierBip = 0; ntfyEnvoye = false;
  if (!sonner) dernierBip = debutAlerte;
}

// ----- mise à jour automatique depuis GitHub -----
// Le pilulier lit release/version.json ; si "firmware" est plus récent que
// FW_VERSION, il télécharge release/firmware.bin et redémarre dessus.
// Jamais pendant une alarme, ni dans les 15 minutes autour d'une prise.
String fwDispo = "";                 // version trouvée sur GitHub (vide = inconnue)
String fwEtat  = "";                 // ce qui s'est passé à la dernière vérification (affiché dans la page)
bool   majDemandee = false;

long versionEnNombre(const String &v) {      // "1.12.3" -> 11203
  long n = 0, acc = 0; int part = 0;
  for (unsigned i = 0; i <= v.length(); i++) {
    char c = i < v.length() ? v[i] : '.';
    if (c >= '0' && c <= '9') acc = acc * 10 + (c - '0');
    else if (c == '.') { n = n * 100 + acc; acc = 0; part++; }
  }
  while (part++ < 3) n *= 100;
  return n;
}

String champJson(const String &j, const char *cle) {
  int i = j.indexOf(String("\"") + cle + "\"");
  if (i < 0) return "";
  i = j.indexOf(':', i); if (i < 0) return "";
  int a = j.indexOf('"', i + 1); if (a < 0) return "";
  int b = j.indexOf('"', a + 1); if (b < 0) return "";
  return j.substring(a + 1, b);
}

bool presDUnePrise() {
  struct tm t;
  if (!heureValide() || !getLocalTime(&t, 10)) return false;
  int maint = t.tm_hour * 60 + t.tm_min;
  for (int p = 0; p < NB_PRISES; p++)
    if (actifPrise[p] && abs(maint - minutesDe(heurePrise[p])) < 15) return true;
  return false;
}

void verifierMiseAJour(bool installer, bool manuel = false) {
  if (!WiFi.isConnected()) { fwEtat = "pas de Wi-Fi"; return; }
  fwEtat = "recherche sur GitHub…";
  String j;
  {
    WiFiClientSecure cli; cli.setInsecure();
    HTTPClient http;
    http.setTimeout(8000);
    if (!http.begin(cli, URL_VERSION)) return;
    if (http.GET() == 200) j = http.getString();
    http.end();
  }
  if (!j.length()) { fwEtat = "GitHub ne répond pas, réessaie plus tard"; return; }
  fwDispo = champJson(j, "firmware");
  String url = champJson(j, "firmware_url");
  if (versionEnNombre(fwDispo) <= versionEnNombre(FW_VERSION)) { fwEtat = "déjà à jour"; return; }
  if (!installer || !url.length()) return;
  if (mode == ALERTE || mode == OUBLI) { fwEtat = "attend : une prise n'est pas encore validée"; return; }
  if (mode == REMPLISSAGE) { fwEtat = "attend : remplissage en cours"; return; }
  if (!manuel && presDUnePrise()) { fwEtat = "attend : une prise est proche"; return; }
  fwEtat = "téléchargement de la version " + fwDispo + "…";
  dessinerMessagePlein("Mise à jour", "version " + fwDispo + "...");
  bobines(false);
  NimBLEDevice::getScan()->stop();
  WiFiClientSecure cli2; cli2.setInsecure();
  httpUpdate.rebootOnUpdate(true);
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  t_httpUpdate_return r = httpUpdate.update(cli2, url);
  // si on arrive ici, la mise à jour a échoué : on continue avec l'ancienne version
  fwEtat = "échec (" + httpUpdate.getLastErrorString() + "), réessaie";
  dessinerMessagePlein("Mise à jour", r == HTTP_UPDATE_NO_UPDATES ? "rien à faire" : "échouée");
  delay(2000);

}

void gererMiseAJour() {
  static uint32_t prochaine = 90000;        // 1re vérification 1 min 30 après le démarrage
  if (majDemandee) { majDemandee = false; verifierMiseAJour(true, true); prochaine = millis() + 6UL * 3600000UL; return; }
  if ((long)(millis() - prochaine) < 0) return;
  prochaine = millis() + 6UL * 3600000UL;   // puis toutes les 6 heures
  verifierMiseAJour(true);
}

// ----- remettre le carrousel où il doit être en ce moment -----
//  - une alarme en cours : sa case ;
//  - sinon : la dernière prise déjà passée aujourd'hui (la suivante s'ouvrira
//    toute seule à son heure) ;
//  - aucune prise passée aujourd'hui : fermé (case 0).
int caseNormale() {
  if ((mode == ALERTE || mode == OUBLI) && caseAlerte > 0) return caseAlerte;
  struct tm t;
  if (!heureValide() || !getLocalTime(&t, 10)) return 0;
  int maint = t.tm_hour * 60 + t.tm_min, derniere = -1;
  for (int p = 0; p < NB_PRISES; p++)
    if (actifPrise[p] && maint >= minutesDe(heurePrise[p])) derniere = p;
  return derniere >= 0 ? numeroCase(jourSemaine(t), derniere) : 0;
}
void remettreEnPlace() {
  if (mode == REMPLISSAGE) mode = REPOS;
  allerCase(caseNormale());
}

// ----- modes -----
int modeActuel() {
  for (int m = 0; m < 6; m++)
    if (MODES[m][0] == actifPrise[0] && MODES[m][1] == actifPrise[1] && MODES[m][2] == actifPrise[2]) return m;
  return -1;
}
void appliquerMode(int m) {
  if (m < 0 || m > 5) return;
  struct tm t; bool ok = heureValide() && getLocalTime(&t, 10);
  prefs.begin("pilulier", false);
  for (int p = 0; p < 3; p++) {
    actifPrise[p] = MODES[m][p];
    prefs.putBool(("pa" + String(p)).c_str(), actifPrise[p]);
    // pas d'alarme immédiate pour une heure déjà passée aujourd'hui
    if (ok && t.tm_hour * 60 + t.tm_min >= minutesDe(heurePrise[p]) + 2) dernierJourDeclenche[p] = t.tm_yday;
  }
  prefs.end();
  if (m == 5 && (mode == ALERTE || mode == OUBLI)) mode = REPOS;
}

// ----- présence (Bluetooth) -----
class ScanTel : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice *d) override {
    if (d->isAdvertisingService(NimBLEUUID(UUID_TEL))) {
      int r = d->getRSSI();
      rssiTel = r;
      if (r >= seuilRssi) vuLe = millis();
    }
  }
} scanTel;

void demarrerPresence() {
  NimBLEDevice::init("Pilulier");
  NimBLEScan *sc = NimBLEDevice::getScan();
  sc->setScanCallbacks(&scanTel, false);    // chaque appareil n'est signalé qu'une fois par écoute
  sc->setActiveScan(false);
  sc->setInterval(100);
  sc->setWindow(50);
  sc->setMaxResults(0);
  // écoute courte (4 s toutes les 30 s, voir gererPresence) : le Wi-Fi garde la radio 95 % du temps
}

bool personnePresente() {
  uint32_t fenetre = (mode == ALERTE || mode == OUBLI) ? 120000UL : 300000UL;
  return presenceActive && vuLe != 0 && millis() - vuLe < fenetre;
}

void gererPresence() {
  static uint32_t t = 0;
  if (millis() - t < 2000) return;
  t = millis();
  static uint32_t tScan = 0;
  NimBLEScan *sc = NimBLEDevice::getScan();
  if (!presenceActive) { if (sc->isScanning()) sc->stop(); }
  // écoute toutes les 30 s pendant une alarme, sinon toutes les 2 min : le Wi-Fi reste libre
  uint32_t ecart = (mode == ALERTE || mode == OUBLI) ? 30000UL : 120000UL;
  if (!presenceActive) {}
  else if (!sc->isScanning() && !enMouvement && (tScan == 0 || millis() - tScan > ecart)) {
    tScan = millis();
    sc->clearResults();
    sc->start(4000, false, true);              // 4 secondes d'écoute
  }
  bool p = personnePresente();
  if (!p && presentAvant) absentDepuis = millis();
  // retour après au moins 3 minutes d'absence, avec une prise pas encore prise
  if (p && !presentAvant && absentDepuis != 0 && millis() - absentDepuis > 180000UL &&
      (mode == ALERTE || mode == OUBLI)) {
    relanceId++;
    relanceJusqua = millis() + 60000UL;
    dernierBip = time(nullptr);
    direArrivee(); delay(1500); direArrivee();
    notifier("Pilulier", "Tu viens d'arriver : prends ton médicament (" + nomCase(caseAlerte) + ")");
  }
  presentAvant = p;
}

void confirmerPris() {
  if (caseAlerte > 0) { prisLe[caseAlerte] = time(nullptr); sauverPris(); }
  mode = PRIS; relanceJusqua = 0; bipOk(); delay(150); direBravo();
  afficherMessage("Pris, merci !");
}

void verifierHoraires() {
  struct tm t;
  if (!heureValide() || !getLocalTime(&t, 10)) return;
  int maint = t.tm_hour * 60 + t.tm_min;
  for (int p = 0; p < NB_PRISES; p++) {
    if (!actifPrise[p] || dernierJourDeclenche[p] == t.tm_yday) continue;
    int h = minutesDe(heurePrise[p]);
    if (maint >= h && maint < h + 2) {                  // fenêtre de 2 minutes
      if (mode == REMPLISSAGE) return;
      declencher(p, t, true);
      return;
    }
  }
}

void gererAlerte() {
  if (mode != ALERTE && mode != OUBLI) return;
  time_t now = time(nullptr);
  long ecoule = now - debutAlerte;
  if (mode == ALERTE && ecoule > rappelMin * 60L) {
    mode = OUBLI;
    if (!ntfyEnvoye) { notifier("Pilulier : prise oubliée", nomCase(caseAlerte) + " pas encore prise"); ntfyEnvoye = true; }
  }
  // voix « C'est l'heure… » : toutes les 20 s pendant 10 min, puis toutes les 2 min,
  // jusqu'à ce qu'on appuie sur la touche ou sur « J'ai pris » (appli / page web)
  long periode = ecoule < 600 ? 20 : 120;
  if (now - dernierBip >= periode) { dernierBip = now; direHeure(); }
}

// ======================================================================
//  Touche TTP223 (appui court / long)
// ======================================================================
void gererTouche() {
  static bool avant = false; static uint32_t t0 = 0; static bool longFait = false;
  static uint32_t tChange = 0; static bool brut = false;
  bool lu = digitalRead(PIN_TOUCHE) != niveauReposTouche;
  if (lu != brut) { brut = lu; tChange = millis(); basculesTouche++; }
  // À travers le plastique, le TTP223 peut « clignoter » quand on garde le doigt :
  // l'appui est pris en compte après 30 ms, mais le relâchement seulement après
  // 300 ms sans contact, sinon un appui long serait coupé en morceaux.
  bool b = avant;
  if (brut && millis() - tChange >= 30) b = true;
  if (!brut && millis() - tChange >= 300) b = false;
  if (b && !avant) { t0 = millis(); longFait = false; appuiDepuis = millis(); dessinerEcran(); }
  if (!b) appuiDepuis = 0;
  if (b && !longFait && millis() - t0 > DUREE_APPUI_LONG) { // appui long
    longFait = true; appuiDepuis = 0;
    if (mode == REPOS || mode == PRIS) {
      struct tm t;
      if (heureValide() && getLocalTime(&t, 10)) {
        int j, e; int p = prochainePrise(t, j, e);
        if (p >= 0 && j == jourSemaine(t)) { bipOk(); declencher(p, t, false); }
        else { bip(600, 150); silence(); afficherMessage("Rien d'autre aujourd'hui"); }
      } else { bip(600, 150); silence(); afficherMessage("Heure inconnue"); }
    } else { bip(600, 150); silence(); }
  }
#if ARDUINO_USB_CDC_ON_BOOT
  if (b != avant) Serial.printf("Touche %s\n", b ? "appuyée" : "relâchée");
#endif
  if (!b && avant && !longFait) {                           // appui court
    if (mode == ALERTE || mode == OUBLI) confirmerPris();
    else if (mode == REMPLISSAGE) {
      int c = caseRemplissageVoisine(caseRemplissage, 1);
      if (!c) { mode = REPOS; remettreEnPlace(); afficherMessage("Remplissage fini"); bipOk(); }
      else { caseRemplissage = c; bip(1000, 60); silence(); allerCase(c); }
    } else {
      // au repos : un petit bip pour montrer que la touche marche
      if (mode == PRIS) mode = REPOS;
      bip(1500, 40); silence();
      afficherMessage("Appui long = ouvrir");
    }
  }
  if (b && appuiDepuis) { static uint32_t tb = 0; if (millis() - tb > 100) { tb = millis(); dessinerEcran(); } }
  avant = b;
}

// ======================================================================
//  Page web
// ======================================================================
String json(const String &s) {
  String r = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') { r += '\\'; r += c; }
    else if (c == '\n') r += "\\n";
    else if (c == '\r') {}
    else if ((uint8_t)c < 32) r += ' ';
    else r += c;
  }
  return r + "\"";
}

// la page web est dans page.h


void pageEtat() {
  struct tm t; String h = "Heure inconnue";
  if (heureValide() && getLocalTime(&t, 10))
    h = String(JOURS[jourSemaine(t)]) + " " + deuxChiffres(t.tm_hour) + ":" + deuxChiffres(t.tm_min);
  const char *nm[] = {"Au repos", "<b style='color:#c05621'>C'est l'heure !</b>", "Prise confirmée",
                      "<b style='color:#c53030'>Prise oubliée</b>", "Remplissage en cours"};
  String s = "{\"fw\":\"" FW_VERSION "\",\"fwDispo\":" + json(fwDispo) + ",\"fwEtat\":" + json(fwEtat) + ",";
  s += "\"heure\":" + json(h) + ",\"mode\":" + json(nm[mode]) + ",\"caseNom\":" + json(nomCase(caseOuv));
  s += ",\"bat\":" + (accuPresent() ? String(tensionBatterie(), 2) : String("0"));
  s += ",\"charge\":" + String(enCharge ? "true" : "false");
  s += ",\"noms\":[";   for (int p = 0; p < 3; p++) s += (p ? "," : "") + json(nomPrise[p]);
  s += "],\"heures\":["; for (int p = 0; p < 3; p++) s += (p ? "," : "") + json(heurePrise[p]);
  s += "],\"actifs\":["; for (int p = 0; p < 3; p++) s += String(p ? "," : "") + (actifPrise[p] ? "true" : "false");
  s += "],\"meds\":[";  for (int p = 0; p < 3; p++) s += (p ? "," : "") + json(medsPrise[p]);
  s += "],\"plus\":[";  for (int c = 0; c < NB_CASES; c++) s += (c ? "," : "") + json(medsCase[c]);
  s += "],\"pris\":[";  for (int c = 0; c < NB_CASES; c++) s += String(c ? "," : "") + (prisLe[c] ? "1" : "0");
  s += "],\"vol\":" + String(volume) + ",\"rap\":" + String(rappelMin) + ",\"lum\":" + String(luminosite);
  s += ",\"ecr\":" + String(typeEcran) + ",\"ret\":" + String(retourne ? "true" : "false");
  s += ",\"ntfy\":" + json(ntfySujet) + ",\"ppt\":" + String(pasParTour) + ",\"dec0\":" + String(decalage0);
  s += ",\"vit\":" + String(vitesseUs) + ",\"sens\":" + String(sensInverse ? "true" : "false");
  s += ",\"wnom\":" + json(wifiNom);
  // pour l'application
  const char *code[] = {"repos", "alerte", "pris", "oubli", "remplissage"};
  s += ",\"etat\":" + json(code[mode]) + ",\"modeP\":" + String(modeActuel());
  s += ",\"alerteNom\":" + json(caseAlerte > 0 ? nomCase(caseAlerte) : String(""));
  s += ",\"alerteMeds\":" + json(caseAlerte > 0 ? medsDeLaCase(caseAlerte) : String(""));
  s += ",\"bascules\":" + String(basculesTouche);
  s += ",\"touche\":" + String(digitalRead(PIN_TOUCHE)) + ",\"toucheRepos\":" + String(niveauReposTouche);
  s += ",\"pasR\":" + String(pasRemplissage) + ",\"remp\":" + String(mode == REMPLISSAGE ? caseRemplissage : 0);
  s += ",\"rempNom\":" + json(mode == REMPLISSAGE ? nomCase(caseRemplissage) : String(""));
  s += ",\"rempMeds\":" + json(mode == REMPLISSAGE ? medsDeLaCase(caseRemplissage) : String(""));
  s += ",\"rempRang\":\"" + String(mode == REMPLISSAGE ? nbCasesRemplissage(caseRemplissage) : 0) + "/" + String(nbCasesRemplissage(NB_CASES)) + "\"";
  s += ",\"relance\":" + String(relanceId) + ",\"present\":" + String(personnePresente() ? "true" : "false");
  s += ",\"rssi\":" + String(rssiTel) + ",\"vuIlYa\":" + String(vuLe ? (millis() - vuLe) / 1000 : -1);
  s += ",\"presAct\":" + String(presenceActive ? "true" : "false") + ",\"seuil\":" + String(seuilRssi);
  {
    struct tm t; String pn = "", ph = "", pj = "", pm = "";
    if (heureValide() && getLocalTime(&t, 10)) {
      int j, e; int p = prochainePrise(t, j, e);
      if (p >= 0) { pn = nomPrise[p]; ph = heurePrise[p]; pj = (j == jourSemaine(t)) ? "aujourd'hui" : JOURS[j]; pm = medsDeLaCase(numeroCase(j, p)); }
    }
    s += ",\"prochNom\":" + json(pn) + ",\"prochHeure\":" + json(ph) + ",\"prochJour\":" + json(pj) + ",\"prochMeds\":" + json(pm);
  }
  s += "}";
  serveur.send(200, "application/json", s);
}

void ok() { serveur.send(200, "text/plain", "ok"); }

String actionAFaire = "";
int    actionCase = 0;

void executerAction() {
  if (!actionAFaire.length() || enMouvement) return;
  String a = actionAFaire;
  if (a == "remplir") {
    mode = REPOS;
    for (int c = 0; c < NB_CASES; c++) prisLe[c] = 0;
    sauverPris();
    caseRemplissage = premiereCaseRemplissage();
    if (!caseRemplissage) caseRemplissage = 1;
    mode = REMPLISSAGE; allerCase(caseRemplissage);
  } else if (a == "suivante" || a == "precedente") {
    if (mode != REMPLISSAGE) { mode = REMPLISSAGE; caseRemplissage = max(caseOuv, 0); }
    int c = caseRemplissageVoisine(caseRemplissage, a == "suivante" ? 1 : -1);
    if (c) { caseRemplissage = c; allerCase(c); }
    else if (a == "suivante") { mode = REPOS; remettreEnPlace(); afficherMessage("Remplissage fini"); bipOk(); }
  } else if (a == "terminer") { mode = REPOS; remettreEnPlace(); }
  else if (a == "fermer") { mode = REPOS; allerCase(0); }
  else if (a == "origine") origine();
  else if (a == "aller") { mode = REPOS; allerCase(actionCase); }
  else if (a == "remettre") remettreEnPlace();
  else if (a == "maj") majDemandee = true;
  else if (a == "test_son") direHeure();
  else if (a == "pris") { if (mode == ALERTE || mode == OUBLI) confirmerPris(); }
  actionAFaire = "";                        // libre pour la demande suivante
}

void installerServeur() {
  serveur.on("/", []() { serveur.send_P(200, "text/html", PAGE); });
  serveur.on("/api/etat", pageEtat);
  serveur.on("/api/meds", HTTP_POST, []() {
    prefs.begin("pilulier", false);
    for (int p = 0; p < 3; p++) { medsPrise[p] = serveur.arg("m" + String(p)); prefs.putString(("pm" + String(p)).c_str(), medsPrise[p]); }
    prefs.end(); ok();
  });
  serveur.on("/api/case", HTTP_POST, []() {
    int c = serveur.arg("c").toInt();
    if (c >= 1 && c < NB_CASES) {
      medsCase[c] = serveur.arg("t");
      prefs.begin("pilulier", false); prefs.putString(("c" + String(c)).c_str(), medsCase[c]); prefs.end();
    }
    ok();
  });
  serveur.on("/api/horaires", HTTP_POST, []() {
    prefs.begin("pilulier", false);
    for (int p = 0; p < 3; p++) {
      String n = serveur.arg("n" + String(p)), h = serveur.arg("h" + String(p));
      if (n.length()) nomPrise[p] = n;
      if (h.length() == 5) heurePrise[p] = h;
      actifPrise[p] = serveur.arg("a" + String(p)) == "1";
      prefs.putString(("pn" + String(p)).c_str(), nomPrise[p]);
      prefs.putString(("ph" + String(p)).c_str(), heurePrise[p]);
      prefs.putBool(("pa" + String(p)).c_str(), actifPrise[p]);
      dernierJourDeclenche[p] = -1;
    }
    // ne pas sonner tout de suite pour une heure déjà passée aujourd'hui
    struct tm t;
    if (heureValide() && getLocalTime(&t, 10))
      for (int p = 0; p < 3; p++) if (t.tm_hour * 60 + t.tm_min >= minutesDe(heurePrise[p]) + 2) dernierJourDeclenche[p] = t.tm_yday;
    prefs.end(); ok();
  });
  serveur.on("/api/reglages", HTTP_POST, []() {
    volume = constrain(serveur.arg("vol").toInt(), 0, 100);
    rappelMin = constrain(serveur.arg("rap").toInt(), 5, 180);
    luminosite = constrain(serveur.arg("lum").toInt(), 10, 255);
    uint8_t e = serveur.arg("ecr").toInt(); bool r = serveur.arg("ret") == "1";
    if (serveur.hasArg("tinv")) {
      niveauReposTouche = serveur.arg("tinv") == "1" ? HIGH : LOW;
      pinMode(PIN_TOUCHE, niveauReposTouche ? INPUT_PULLUP : INPUT_PULLDOWN);
    }
    ntfySujet = serveur.arg("ntfy"); ntfySujet.trim();
    bool reinit = (e != typeEcran) || (r != retourne);
    typeEcran = e; retourne = r;
    prefs.begin("pilulier", false);
    prefs.putInt("vol", volume); prefs.putInt("rap", rappelMin); prefs.putInt("lum", luminosite);
    prefs.putUChar("ecr", typeEcran); prefs.putBool("ret", retourne); prefs.putString("ntfy", ntfySujet);
    prefs.putBool("tinv", niveauReposTouche == HIGH);
    prefs.end();
    lumiere(luminosite);
    if (reinit) initEcran();
    ok();
  });
  serveur.on("/api/moteur", HTTP_POST, []() {
    pasParTour = constrain(serveur.arg("ppt").toInt(), 500, 20000);
    decalage0 = constrain(serveur.arg("dec0").toInt(), -2000, 2000);
    vitesseUs = constrain(serveur.arg("vit").toInt(), 800, 5000);
    sensInverse = serveur.arg("sens") == "1";
    prefs.begin("pilulier", false);
    prefs.putInt("ppt", pasParTour); prefs.putInt("dec0", decalage0); prefs.putInt("vit", vitesseUs); prefs.putBool("sens", sensInverse);
    prefs.end(); ok();
  });
  // calage des cases : change le réglage, l'enregistre et amène tout de suite la case demandée
  serveur.on("/api/calage", HTTP_POST, []() {
    if (enMouvement || actionAFaire.length()) { serveur.send(503, "text/plain", "occupe"); return; }
    if (serveur.hasArg("dec0")) decalage0 = constrain(serveur.arg("dec0").toInt(), -2000, 2000);
    if (serveur.hasArg("ppt"))  pasParTour = constrain(serveur.arg("ppt").toInt(), 500, 20000);
    prefs.begin("pilulier", false); prefs.putInt("ppt", pasParTour); prefs.putInt("dec0", decalage0); prefs.end();
    if (serveur.hasArg("c")) { actionAFaire = "aller"; actionCase = serveur.arg("c").toInt(); }
    ok();
  });
  serveur.on("/api/mode", HTTP_POST, []() { appliquerMode(serveur.arg("m").toInt()); ok(); });
  serveur.on("/api/pris", HTTP_POST, []() {
    if (enMouvement || actionAFaire.length()) { serveur.send(503, "text/plain", "occupe"); return; }
    if (mode == ALERTE || mode == OUBLI) actionAFaire = "pris";
    ok(); });
  serveur.on("/api/presence", HTTP_POST, []() {
    presenceActive = serveur.arg("act") == "1";
    if (serveur.hasArg("seuil")) seuilRssi = constrain(serveur.arg("seuil").toInt(), -100, -40);
    prefs.begin("pilulier", false); prefs.putBool("pres", presenceActive); prefs.putInt("seuil", seuilRssi); prefs.end();
    ok();
  });
  serveur.on("/api/wifi", HTTP_POST, []() {
    prefs.begin("pilulier", false);
    prefs.putString("wnom", serveur.arg("nom"));
    if (serveur.arg("mdp").length()) prefs.putString("wmdp", serveur.arg("mdp"));
    prefs.end(); ok(); delay(800); ESP.restart();
  });
  serveur.on("/api/heure", HTTP_POST, []() {
    struct timeval tv = {(time_t)serveur.arg("t").toInt(), 0};
    settimeofday(&tv, nullptr); ok();
  });
  // Les demandes qui font tourner le moteur sont seulement NOTÉES ici, puis
  // exécutées dans loop() : un moteur qui tourne pendant qu'on répond à une
  // page bloquait le serveur web (latence, boutons qui marchent 1 fois sur 2).
  serveur.on("/api/action", []() {
    if (enMouvement || actionAFaire.length()) { serveur.send(503, "text/plain", "occupe"); return; }
    if (serveur.hasArg("p")) {
      pasRemplissage = constrain(serveur.arg("p").toInt(), 0, 3);
      prefs.begin("pilulier", false); prefs.putInt("pasR", pasRemplissage); prefs.end();
    }
    actionAFaire = serveur.arg("a");
    actionCase = serveur.arg("c").toInt();
    ok();
  });
  serveur.begin();
}

// ======================================================================
//  Wi-Fi
// ======================================================================
// Si la box est perdue, on relance la connexion (sans redémarrer le pilulier)
void surveillerWifi() {
  static uint32_t t = 0, perduDepuis = 0;
  if (millis() - t < 5000 || !wifiNom.length()) return;
  t = millis();
  if (WiFi.isConnected()) { perduDepuis = 0; return; }
  if (!perduDepuis) perduDepuis = millis();
  if (millis() - perduDepuis > 20000) {                 // 20 s sans Wi-Fi : on recommence
#if ARDUINO_USB_CDC_ON_BOOT
    Serial.println("Wi-Fi perdu : nouvelle connexion");
#endif
    WiFi.disconnect();
    WiFi.begin(wifiNom.c_str(), wifiMdp.c_str());
    perduDepuis = millis();
  }
}

void demarrerWifi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("pilulier");
  WiFi.setAutoReconnect(true);
  WiFi.setTxPower(WIFI_POWER_15dBm);          // un peu moins fort : moins de pic de courant
  if (wifiNom.length()) {
    dessinerMessagePlein("Connexion Wi-Fi", wifiNom);
    WiFi.begin(wifiNom.c_str(), wifiMdp.c_str());
    for (int i = 0; i < 40 && !WiFi.isConnected(); i++) delay(250);
  }
  if (!WiFi.isConnected()) {
    modeAP = true;
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP("Pilulier-Config");
    if (wifiNom.length()) WiFi.begin(wifiNom.c_str(), wifiMdp.c_str());   // continue d'essayer
    dessinerMessagePlein("Wi-Fi : Pilulier-Config", "puis 192.168.4.1");
    delay(2500);
  }
  configTzTime(TZ_PARIS, "pool.ntp.org", "time.google.com");
  MDNS.begin("pilulier");
  MDNS.addService("http", "tcp", 80);
  ArduinoOTA.setHostname("pilulier");
  ArduinoOTA.setPassword(OTA_MDP);
  ArduinoOTA.onStart([]() {
    bobines(false);
    NimBLEDevice::getScan()->stop();          // le Bluetooth libère la radio pendant l'envoi
    presenceActive = false;                   // (pas enregistré : revient au redémarrage)
    dessinerMessagePlein("Mise à jour", "ne pas débrancher");
  });
  ArduinoOTA.onError([](ota_error_t e) { dessinerMessagePlein("Mise à jour", "coupée, réessaie"); delay(1500); ESP.restart(); });
  ArduinoOTA.begin();
}

// ======================================================================
void setup() {
  verifierAccuAuDemarrage();
  // l'ampli en premier : tant que ses fils « flottent », il grésille
  i2s.setPins(PIN_I2S_BCLK, PIN_I2S_LRC, PIN_I2S_DIN);
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
  silence();
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.begin(115200);                       // moniteur série par l'USB (pas par TX/RX)
#endif
  for (int i = 0; i < 4; i++) { pinMode(PINS_M[i], OUTPUT); digitalWrite(PINS_M[i], LOW); }
  pinMode(PIN_TOUCHE, INPUT_PULLDOWN);       // si le fil de la touche est mal branché, l'entrée reste au repos
  delay(20);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.printf("Touche : %s\n", niveauReposTouche ? "inversée" : "normale");
#endif
  analogSetPinAttenuation(PIN_BAT, ADC_11db);
  memset(prisLe, 0, sizeof(prisLe));
  chargerReglages();
  initEcran();
  dessinerMessagePlein("Pilulier " FW_VERSION, "démarrage...");
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.printf("Pilulier : écran %s, rétroéclairage %s\n", typeEcran == 0 ? "black tab" : typeEcran == 1 ? "green tab" : "red tab",
                blPwm ? "PWM OK" : "PWM refusé -> allumé à fond");
#endif


  // pourquoi la carte a-t-elle redémarré ? (affiché 3 s si c'est un manque de tension)
  esp_reset_reason_t raison = esp_reset_reason();
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.printf("Raison du démarrage : %d\n", (int)raison);
#endif
  if (raison == ESP_RST_BROWNOUT) {
    dessinerMessagePlein("Redémarrage :", "tension trop basse !");
    delay(3000);
  }

  // le moteur d'abord, le Wi-Fi ensuite : jamais les deux en même temps (moins de pic de courant)
  origine();
  demarrerWifi();
  installerServeur();
  demarrerPresence();

  // attendre l'heure (10 s maxi), puis ouvrir la dernière prise passée aujourd'hui
  for (int i = 0; i < 40 && !heureValide(); i++) delay(250);
  struct tm t;
  if (heureValide() && getLocalTime(&t, 10)) {
    int maint = t.tm_hour * 60 + t.tm_min, derniere = -1;
    for (int p = 0; p < NB_PRISES; p++)
      if (actifPrise[p] && maint >= minutesDe(heurePrise[p])) { dernierJourDeclenche[p] = t.tm_yday; derniere = p; }
    if (derniere >= 0) allerCase(numeroCase(jourSemaine(t), derniere));
  }
}

void loop() {
  serveur.handleClient();
  ArduinoOTA.handle();
  gererTouche();
  executerAction();
  static uint32_t tVerif = 0, tEcran = 0;
  if (millis() - tVerif > 1000) { tVerif = millis(); verifierHoraires(); gererAlerte(); }
  surveillerAccu();
  gererPresence();
  surveillerWifi();
  suivreCharge();
  gererMiseAJour();
  if (millis() - tEcran > 250) { tEcran = millis(); dessinerEcran(); }
  // en mode point d'accès : dès que la box répond, on coupe le point d'accès
  if (modeAP && WiFi.isConnected() && millis() > 120000) { WiFi.softAPdisconnect(true); modeAP = false; }
}

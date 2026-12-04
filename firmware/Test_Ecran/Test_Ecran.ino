/* =====================================================================
   TEST DE L'ÉCRAN TFT 1,8" – essai de toutes les variantes
   Carte : ESP32S3 Dev Module, USB CDC On Boot : Enabled
   Moniteur série : 115200 bauds

   Branchement (le même que le pilulier) :
     SCL -> 12   SDA -> 11   CS -> 5   DC -> 6   RES -> 3
     BL  -> 3V3 (pour ce test)   VCC -> 3V3   GND -> GND

   Le programme essaie 8 réglages, l'un après l'autre (4 s chacun).
   Quand l'écran affiche des couleurs et « ESSAI n », note le numéro
   affiché dans le moniteur série et envoie-le-moi.
   ===================================================================== */
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <Adafruit_ST7789.h>

#define PIN_SCK  12
#define PIN_MOSI 11
#define PIN_CS    5
#define PIN_DC    6
#define PIN_RST   3

Adafruit_ST7735 tft(&SPI, PIN_CS, PIN_DC, PIN_RST);
Adafruit_ST7789 tft89(&SPI, PIN_CS, PIN_DC, PIN_RST);

struct Essai { const char *nom; int type; uint32_t vitesse; };
// type : 0..4 = ST7735 (black, green, red, 144green, B) ; 9 = ST7789
Essai essais[] = {
  {"ST7735 black tab, lent (4 MHz)", 0,  4000000},
  {"ST7735 green tab, lent",         1,  4000000},
  {"ST7735 red tab, lent",           2,  4000000},
  {"ST7735 modele B, lent",          4,  4000000},
  {"ST7735 black tab, 1 MHz",        0,  1000000},
  {"ST7735 green tab, 1 MHz",        1,  1000000},
  {"ST7789 128x160, lent",           9,  4000000},
  {"ST7735 black tab, rapide 27 MHz",0, 27000000},
};
const int NB = sizeof(essais) / sizeof(essais[0]);

void ecrire(Adafruit_SPITFT &d, int n) {
  uint16_t c[] = {0xF800, 0x07E0, 0x001F};
  for (int i = 0; i < 3; i++) { d.fillScreen(c[i]); delay(500); }
  d.fillScreen(0x0000);
  d.setTextColor(0xFFFF); d.setTextSize(2);
  d.setCursor(8, 20); d.print("ESSAI ");
  d.print(n);
  d.setTextSize(1); d.setCursor(8, 60); d.print(essais[n - 1].nom);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== Test écran : 8 réglages ===");
  SPI.begin(PIN_SCK, -1, PIN_MOSI);
}

void loop() {
  for (int i = 0; i < NB; i++) {
    Essai &e = essais[i];
    Serial.printf("ESSAI %d : %s\n", i + 1, e.nom);
    if (e.type == 9) {
      tft89.init(128, 160);
      tft89.setSPISpeed(e.vitesse);
      tft89.setRotation(1);
      ecrire(tft89, i + 1);
    } else {
      if (e.type == 4) tft.initB();
      else tft.initR(e.type == 0 ? INITR_BLACKTAB : e.type == 1 ? INITR_GREENTAB :
                     e.type == 2 ? INITR_REDTAB : INITR_144GREENTAB);
      tft.setSPISpeed(e.vitesse);
      tft.setRotation(1);
      ecrire(tft, i + 1);
    }
    delay(2500);
  }
  Serial.println("--- on recommence ---");
}

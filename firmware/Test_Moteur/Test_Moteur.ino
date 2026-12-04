/* =====================================================================
   TEST DU MODULE ULN2003 ET DU MOTEUR – pilulier
   Carte : ESP32S3 Dev Module, USB CDC On Boot : Enabled
   Moniteur série : 115200 bauds

   Branchement :
     IN1 -> 1   IN2 -> 2   IN3 -> 4   IN4 -> 7
     module « − » -> GND de l'ESP     module « + » -> 5V de l'ESP
     cavalier sur les 2 picots qui ne sont PAS « − + »

   1re partie (8 s) : les LED A, B, C, D s'allument une par une, lentement.
   2e partie        : le moteur fait 1/4 de tour dans un sens, puis dans l'autre.
   ===================================================================== */
const int PINS[4] = {1, 2, 4, 7};
const uint8_t SEQ[8][4] = {
  {1,0,0,0},{1,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,1,1},{0,0,0,1},{1,0,0,1}};

void sortie(int a, int b, int c, int d) {
  digitalWrite(PINS[0], a); digitalWrite(PINS[1], b);
  digitalWrite(PINS[2], c); digitalWrite(PINS[3], d);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  for (int i = 0; i < 4; i++) pinMode(PINS[i], OUTPUT);
  sortie(0, 0, 0, 0);
  Serial.println("\n=== Test moteur pilulier ===");
}

void loop() {
  // 1) LED une par une
  const char *noms[4] = {"IN1 (broche 1) -> LED A", "IN2 (broche 2) -> LED B",
                         "IN3 (broche 4) -> LED C", "IN4 (broche 7) -> LED D"};
  for (int i = 0; i < 4; i++) {
    sortie(i == 0, i == 1, i == 2, i == 3);
    Serial.println(noms[i]);
    delay(2000);
  }
  sortie(0, 0, 0, 0);

  // 2) le moteur tourne (1024 demi-pas dans chaque sens)
  Serial.println("Moteur : sens 1");
  int ph = 0;
  for (int n = 0; n < 1024; n++) {
    ph = (ph + 1) & 7;
    sortie(SEQ[ph][0], SEQ[ph][1], SEQ[ph][2], SEQ[ph][3]);
    delayMicroseconds(2000);
  }
  Serial.println("Moteur : sens 2");
  for (int n = 0; n < 1024; n++) {
    ph = (ph + 7) & 7;
    sortie(SEQ[ph][0], SEQ[ph][1], SEQ[ph][2], SEQ[ph][3]);
    delayMicroseconds(2000);
  }
  sortie(0, 0, 0, 0);
  Serial.println("--- pause 2 s ---");
  delay(2000);
}

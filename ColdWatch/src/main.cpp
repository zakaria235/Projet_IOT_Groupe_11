
#define BLYNK_TEMPLATE_ID "TMPL2dOhGL-tK"
#define BLYNK_TEMPLATE_NAME "Suivi de la chaîne du froid"
#define BLYNK_AUTH_TOKEN "Sylw5btqO8W5URom0Jzlb6qAaTW_ml3O"


#define BLYNK_PRINT Serial


#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

// ===================================
// 1. Configuration Wi-Fi
// ===================================

char ssid[] = "Wokwi-GUEST";
char pass[] = "";

// ===================================
// 2. Broches ESP32
// ===================================

#define DHTPIN 15
#define DHTTYPE DHT22

const int PIN_PORTE = 27;

const int LED_VERTE = 18;
const int LED_ROUGE = 19;
const int BUZZER = 26;

// ===================================
// 3. Initialisation du DHT22
// ===================================

DHT dht(DHTPIN, DHTTYPE);

// ===================================
// 4. Parametres de la chambre froide
// ===================================

// Temperature simulee
float temperature = -4.0;

const float TEMP_INITIALE = -4.0;
const float TEMP_AVERTISSEMENT = 6.0;
const float TEMP_DANGER = 8.0;

const float VITESSE_TEMP = 0.2;

// Etats
bool porteFermee = true;
bool alerte = false;
bool etatAlarme = false;

// ===================================
// 5. Configuration Blynk
// ===================================

BlynkTimer timer;

// Gestion du temps
unsigned long dernierClignotement = 0;

const unsigned long INTERVALLE_ALARME = 500;


// ===================================
// 6. Simulation de la temperature
// ===================================

void simulerTemperature() {

  if (!porteFermee) {

    // Porte ouverte : temperature augmente
    temperature += VITESSE_TEMP;

  } else {

    // Porte fermee : temperature diminue
    temperature -= VITESSE_TEMP;

    // Temperature minimale : -4 C
    if (temperature < TEMP_INITIALE) {
      temperature = TEMP_INITIALE;
    }
  }

  // Eviter les erreurs d'affichage decimales
  temperature = round(temperature * 10.0) / 10.0;
}


// ===================================
// 7. Gestion des LEDs et du buzzer
// ===================================

void gererAlarme() {

  unsigned long tempsActuel = millis();

  // CAS 1 : Temperature inferieure a 6 C
  if (temperature < TEMP_AVERTISSEMENT) {

    digitalWrite(LED_VERTE, HIGH);
    digitalWrite(LED_ROUGE, LOW);

    noTone(BUZZER);

    etatAlarme = false;

    dernierClignotement = tempsActuel;
  }

  // CAS 2 : Temperature entre 6 et 8 C
  else if (temperature < TEMP_DANGER) {

    // LED verte eteinte
    digitalWrite(LED_VERTE, LOW);

    // LED rouge allumee en continu
    digitalWrite(LED_ROUGE, HIGH);

    noTone(BUZZER);

    etatAlarme = false;

    dernierClignotement = tempsActuel;
  }

  // CAS 3 : Temperature superieure ou egale a 8 C
  else {

    // LED verte toujours eteinte
    digitalWrite(LED_VERTE, LOW);

    // Clignotement de la LED rouge
    if (tempsActuel - dernierClignotement >= INTERVALLE_ALARME) {

      dernierClignotement = tempsActuel;

      etatAlarme = !etatAlarme;

      digitalWrite(LED_ROUGE, etatAlarme);

      // Buzzer synchronise avec la LED rouge
      if (etatAlarme) {

        tone(BUZZER, 2000);

      } else {

        noTone(BUZZER);
      }
    }
  }

  alerte = (temperature >= TEMP_AVERTISSEMENT);
}


// ===================================
// 8. Lecture de la porte
// ===================================

void lirePorte() {

  // HIGH = porte fermee
  // LOW = porte ouverte

  porteFermee = (digitalRead(PIN_PORTE) == HIGH);
}


// ===================================
// 9. Envoi des donnees vers Blynk
// ===================================

void envoyerDonnees() {

  if (Blynk.connected()) {

    // V0 : Temperature simulee
    Blynk.virtualWrite(V0, temperature);

    // V1 : Etat de la porte
    Blynk.virtualWrite(V1,
      porteFermee ? "FERMEE" : "OUVERTE");

    // V2 : Etat de l'alerte
    if (temperature >= TEMP_DANGER) {

      Blynk.virtualWrite(V2, "DANGER");

    } else if (temperature >= TEMP_AVERTISSEMENT) {

      Blynk.virtualWrite(V2, "AVERTISSEMENT");

    } else {

      Blynk.virtualWrite(V2, "NORMAL");
    }

  }
}


// ===================================
// 10. Configuration initiale
// ===================================

void setup() {

  Serial.begin(115200);

  // Initialisation du DHT22
  dht.begin();

  // Bouton de porte
  pinMode(PIN_PORTE, INPUT_PULLUP);

  // LEDs et buzzer
  pinMode(LED_VERTE, OUTPUT);
  pinMode(LED_ROUGE, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  // Temperature initiale
  temperature = TEMP_INITIALE;

  // Etat initial des composants
  digitalWrite(LED_VERTE, HIGH);
  digitalWrite(LED_ROUGE, LOW);

  noTone(BUZZER);

  Serial.println("==============================");
  Serial.println(" DEMARRAGE CHAMBRE FROIDE");
  Serial.println("==============================");

  Serial.println("Capteur DHT22 initialise");
  Serial.println("Temperature initiale : -4.0 C");

  // Connexion Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Initialisation du temps
  dernierClignotement = millis();

  // Lecture de la porte chaque 50 ms
  timer.setInterval(50L, lirePorte);

  // Augmentation/diminution temperature chaque seconde
  timer.setInterval(1000L, simulerTemperature);

  // Gestion des LEDs et buzzer
  timer.setInterval(50L, gererAlarme);

  // Envoi des donnees vers Blynk chaque seconde
  timer.setInterval(1000L, envoyerDonnees);

  Serial.println("Systeme demarre !");
  Serial.println("==============================");
}


// ===================================
// 11. Programme principal
// ===================================

void loop() {

  Blynk.run();

  timer.run();

  // Affichage dans Serial Monitor
  static unsigned long dernierAffichage = 0;

  if (millis() - dernierAffichage >= 1000) {

    dernierAffichage = millis();

    Serial.println("-----------------------------");

    Serial.print("Temperature : ");
    Serial.print(temperature, 1);
    Serial.println(" C");

    Serial.print("Porte : ");

    Serial.println(
      porteFermee ? "FERMEE" : "OUVERTE"
    );

    Serial.print("Etat : ");

    if (temperature >= TEMP_DANGER) {

      Serial.println("DANGER");

    } else if (temperature >= TEMP_AVERTISSEMENT) {

      Serial.println("AVERTISSEMENT");

    } else {

      Serial.println("NORMAL");
    }

    Serial.println("-----------------------------");
  }
}

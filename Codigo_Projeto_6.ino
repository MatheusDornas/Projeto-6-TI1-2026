#include <SoftwareSerial.h>
#include <Servo.h>

// Definição das variáveis dos sensores
int temp, leituraTEMP, leituraUMID1, leituraUMID2, leituraUMID3,
	mediaUMID, leituraLUMI, valorPot;    
char teste;

// --- Variáveis do Bluetooth ---
char comandoBT;                  // Comando recebido via Bluetooth (HC-05)
char comandoUSB;                 // Comando recebido via Monitor Serial (USB) para o funcionamento no Tinkercad
unsigned long ultimoEnvioBT;      // Controla o intervalo de envio de dados via Bluetooth
const int intervaloEnvioBT = 1500; // Envia dados a cada 1,5s

// --- Variáveis do Servo (regador) ---
bool regando = false;             // Indica se a rotina de regar está ativa
unsigned long tempoInicioRega;    // Marca o instante em que a rega começou
unsigned long ultimoMovimento;    // Controla o tempo entre cada "balanço" do servo
const int duracaoRega = 4000;     // Duração total da rega em milissegundos (4s)
const int intervaloMovimento = 300; // Intervalo entre cada movimento do servo
bool servoNaPosicaoAlta = false;  // Controla a posição atual do servo

// Pinos 10 (RX) e 11 (TX) ligados ao módulo HC-05
SoftwareSerial bluetooth(10, 11);
Servo regador;

void setup(){
    Serial.begin(9600);     // Comunicação USB (Monitor Serial do Tinkercad)
  	bluetooth.begin(9600);  // Comunicação com o módulo HC-05
  
    // Definição dos pinos de saída
  	pinMode(8, OUTPUT);
    pinMode(7, OUTPUT);
    pinMode(6, OUTPUT);
    pinMode(5, OUTPUT);
    pinMode(4, OUTPUT);
  	pinMode(3, OUTPUT);
  	// Acende o LED verde para mostrar que o sistema está ligado
    digitalWrite(4, HIGH);
  
  	Serial.println("Sistema iniciado. Digite 'R' no Monitor Serial");
  	Serial.println("ou envie 'R' via Bluetooth para acionar a rega.");
}

// Verifica se chegou um comando de rega, tanto via Bluetooth quanto via USB
void verificarComandoRega(){
  	if(bluetooth.available()){
    	comandoBT = bluetooth.read();
    	if(comandoBT == 'R' && !regando){
      		iniciarRega("Bluetooth");
    	}
  	}
  
  	if(Serial.available()){
    	comandoUSB = Serial.read();
    	if(comandoUSB == 'R' && !regando){
      		iniciarRega("Monitor Serial (USB)");
    	}
      	else if(comandoUSB == 't'){
        	rotinaDeTestes();
      	}
  	}
}

// Inicia a rotina de rega, conectando o servo apenas neste momento
void iniciarRega(String origem){
	regando = true;
  	tempoInicioRega = millis();
  	ultimoMovimento = millis();
  	regador.attach(9);
  	Serial.print("Rega iniciada via ");
  	Serial.println(origem);
}

// Move o servo simulando o regador
void acionarRegador(){
  	if(regando){
    	// Alterna a posição do servo a cada "intervaloMovimento" ms
    	if(millis() - ultimoMovimento >= intervaloMovimento){
      		servoNaPosicaoAlta = !servoNaPosicaoAlta;
      		if (servoNaPosicaoAlta) regador.write(90);
			else regador.write(0);
      		ultimoMovimento = millis();
    	}
    	
    	// Verifica se o tempo total de rega já terminou
    	if(millis() - tempoInicioRega >= duracaoRega){
      		regando = false;
      		regador.write(0);
      		delay(300); // Pequena pausa para o servo alcançar a posição 0 antes de desconectar
      		regador.detach(); // Desconecta o servo
      		Serial.println("Rega finalizada.");
    	}
  	}
}

// Envia os dados dos sensores via Bluetooth
void enviarDadosBluetooth(){
  	if(millis() - ultimoEnvioBT >= intervaloEnvioBT){
    	bluetooth.print("UMID:");
    	bluetooth.print(mediaUMID);
    	bluetooth.print(";TEMP:");
    	bluetooth.println(temp);
    	ultimoEnvioBT = millis();
  	}
}

void loop(){
  	verificarComandoRega();
  	acionarRegador();
  
  	// Média móvel da umidade
  	leituraUMID1 = analogRead(A2);
  	leituraUMID2 = analogRead(A2);
  	leituraUMID3 = analogRead(A2);
  	mediaUMID = (leituraUMID1 + leituraUMID2 + leituraUMID3)/3;
  
  	// Leitura da intensidade da luz
    leituraLUMI = analogRead(A1);
  
  	// Caso a luminosidade esteja baixa (noite), a planta precisa de menos água
  	if(leituraLUMI > 250){
  		if (mediaUMID < 250) tone(8, 400);
  		else noTone(8);
    }
  	else{
    	if (mediaUMID < 175) tone(8, 400);
  		else noTone(8);
    }
  
  	// Lê a temperatura
    leituraTEMP = analogRead(A0);
    temp = ((leituraTEMP * (5.0 / 1023.0)) - 0.5) * 100.0; 
  
  	// Lê o valor do potenciômetro (0 a 1023)
  	valorPot = analogRead(A3);
  
  	// Muda a cor do LED RGB de acordo com a temperatura
  	if(leituraTEMP <= valorPot)
  	{
      	digitalWrite(3, LOW);
  		if(temp >= 20 && temp <= 30){
    		digitalWrite(7, 0);
      		digitalWrite(6, 0);
      		digitalWrite(5, 255);
    	}
  		else if(temp < 20){
    		digitalWrite(7, 0);
      		digitalWrite(6, 255);
      		digitalWrite(5, 0);
    	}
  		else if(temp > 30){
    		digitalWrite(7, 255);
      		digitalWrite(6, 0);
      		digitalWrite(5, 0);
    	}
    }
  	else{
    	digitalWrite(3, HIGH);
      	digitalWrite(7, 0);
      	digitalWrite(6, 0);
      	digitalWrite(5, 0);
  	}

  	enviarDadosBluetooth();
}

// Rotina de testes, chamada ao digitar 't' no Monitor Serial
void rotinaDeTestes(){
	noTone(8);
	Serial.println("--- Inicio da rotina de testes ---");
	delay(1000);
    Serial.println("** Leitura do sensor de temperatura **");
    Serial.println(leituraTEMP);
	delay(1000);
    Serial.println("** Temperatura em graus **");
    Serial.println(temp);
	delay(1000);
  	Serial.println("** Leitura Potenciometro **");
  	Serial.println(valorPot);
	delay(1000);
  	Serial.println("** Valor Umidade *");
  	Serial.println(mediaUMID);
	delay(1000);
  	Serial.println("** Valor Luminosidade **");
  	Serial.println(leituraLUMI);
	delay(1000);
  	Serial.println("** Teste do Servo (Regador) **");
  	regador.attach(9);
  	regador.write(90);
  	delay(1000);
  	regador.write(0);
  	delay(300);
  	regador.detach();
	delay(1000);
	Serial.println("** Teste do LED RGB **");
	delay(500);
	Serial.println("~ Azul");
  	digitalWrite(7, 0);
  	digitalWrite(6, 255);
  	digitalWrite(5, 0);
	delay(1500);
	Serial.println("~ Verde");
  	digitalWrite(7, 0);
  	digitalWrite(6, 0);
  	digitalWrite(5, 255);
	delay(1500);
	Serial.println("~ Vermelho");
  	digitalWrite(7, 255);
  	digitalWrite(6, 0);
  	digitalWrite(5, 0);
  	delay(1500);
	Serial.println("** Teste do Buzzer **");
	tone(8, 550, 7000);
	delay(1000);
}
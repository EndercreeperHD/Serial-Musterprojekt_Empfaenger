/*
  EMPFÄNGER (Receiver) 

  Voraussetzungen:
    - Ein virtuelles COM-Port-Paar (z. B. mit HHD Virtual Serial Port Tool).
      Beispiel: COM1 <-> COM2, wobei der SENDER auf COM1, der EMPFÄNGER auf COM2 liegt.

  Wichtige Hinweise:
    - Diese Beispiel-„main“ nutzt eine Serial-Klasse (Header: Serial/Serial.h).
    - In dieser Version sind Lese-Operationen KLASSISCH BLOCKIEREND:
        read()     -> wartet, bis mindestens 1 Byte empfangen wurde (oder Fehler)
        read(buf,n)-> liest mindestens 1 Byte und anschließend alle sofort verfügbaren Bytes
        readLine() -> wartet, bis ein '\n' empfangen wurde und liefert die Zeile ohne '\n'

    - Handshake: Der Empfänger setzt DTR=true, der Sender sieht das als DSR=true.

  Tipp:
    - Da read()/readLine() blockieren, kehrt das Programm an diesen Stellen erst zurück,
      wenn tatsächlich Daten angekommen sind. Wenn gerade niemand sendet, "hängt" es dort
      absichtlich und verschwendet keine CPU-Zeit – klassisches serielles Verhalten.
*/

#include "Serial/Serial.h"   // Serial-Klasse liegt im Ordner Serial/Serial  (siehe VS-Projektordner)
#include <iostream>
#include <cstring>
using namespace std;

// Übertragungs-Steuerzeichen (für spätere Protokoll-Erweiterungen nützlich)
unsigned char ETX = 0x03; // End of Text (Ende eines Datenblocks)
unsigned char ACK = 0x06; // Acknowledge (fehlerfreie Übertragung)
unsigned char NAK = 0x15; // No Acknowledge (fehlerhafte Übertragung)
unsigned char SOH = 0x01; // Start of Heading (Start eines Blockes)
unsigned char EOT = 0x04; // End of Transmission (Ende der Übertragung)
unsigned char CAN = 0x18; // Cancel (Abbruch der Übertragung)

int main()
{
    // COM-Port-Nummer: hier zur Demo fest verdrahtet (statt cin >> port_nr)
    string port_nr = "2";   // Beispiel: Empfänger auf COM2
    cout << "COM Port Nummer (Empfaenger): " << port_nr << endl;

    // "COM" + Nummer ergibt den Portnamen (z. B. "COM2")
    string serieller_port("COM");
    serieller_port += port_nr;

    Serial* com = new Serial((string)serieller_port, 9600, 8, ONESTOPBIT, NOPARITY);

    if (!com->open()) {
        cout << "Schnittstelle Empfaenger konnte NICHT geoeffnet werden. Programmabbruch!" << endl;
        return -99;
    }
    cout << "Schnittstelle Empfaenger geoeffnet" << endl;/*
    // Signalisiere mit DTR=true, dass der Empfänger bereit ist.
    // (HHD setzt DTR oft automatisch auf true; hier dennoch explizit.)
    cout << "Stelle DTR auf true, um Empfangsbereitschaft zu signalisieren." << endl;
    com->setDTR(true);

    string input;
    do {
        com->write(ACK);
        input += com->read();
    } while (input.size() == 0);
    char buff;
    do {
        buff = com->read();
        input += buff;
    } while (buff != ETX);
    cout << "FinalInput : " << input << "\n";*/
    com->write(NAK);
    Sleep(10);

    string botschaft;
    unsigned char block[132] = { NULL };
    int checksum = 0;
    bool mehrblocke = true;
    for (int i = 1; i < 256; i++) {
        cout << "Block wird eingelesen\n";
        // liest Block ein 
        for (int j = 0; j < 132;j++) {
            block[j] = com->read();
            if (block[j] == EOT) mehrblocke = false;
            if (mehrblocke == true && j > 2 && j < 131) botschaft += block[j];
        }
        if (mehrblocke == false) {
            cout << "Benndingung der Uebertragung bestaetigt\n";
            com->write(ACK);
            break;
        } 
        // ueberprueft die Checksumme
        for (int j = 0; j < 128; j++) {
            checksum += block[3 + j];
        }
        checksum %= 256;
        if (block[131] == checksum) {
            cout << "checksumme ist ok\n";
            com->write(ACK);
        }
        else {
            com->write(NAK);
            cout << "checksumme nicht ok\n";
            cout << (int)block[0] << "|" << (int)block[1] << "|" << (int)block[2] << "|";
            for (int j = 0; j < 128; j++) {
                cout << block[j + 3];
            }
            cout << "|" << (int)block[131] << "\n";
            
        }
        cout << "Block eingelsesn\n";
    }
    cout << "Botschaft: " << botschaft << "\n";
    com->close();
    return 0;
}

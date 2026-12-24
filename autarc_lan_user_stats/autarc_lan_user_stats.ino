#include <SPI.h>
#include <Ethernet.h>
#include <EEPROM.h>
#include <stdio.h>
#include <string.h>
// See https://github.com/BlakeFoster/Arduino-Ping/
#include "ICMPPing.h"
#include "default_config.h"

#ifdef LOG_TO_SD_AND_SERIAL
  #define LOG_TO_SD
#endif

#ifdef LOG_TO_SD
  //#include <SD.h>
#endif

//________________________Prototypes of functions______________________________
//Prototypes IP-functions
void print_message(const char *message);
void print_message(const __FlashStringHelper *message);
void print_message_ln(const char *message);
void print_message_ln(const __FlashStringHelper *message);

char* mac_to_char(byte mac[6]);
char return_mac_to_char[18];
char* ip_to_char(byte ip[4]);
char return_ip_to_char[16];
void readSubnettingIP(void);
char tryDHCP(void);
void getNetworkName(void);
char compare_CharArray(char *char1, char *char2, char sizechar1, char sizechar2);
char connect_getNetworkName(EthernetClient &client);
void startConnection(void);
char renewDHCP(void);
void readConnectionValues(void);
void printConnectionDetails(void);
byte send_info_to_server_troublehandler(void);
byte send_info_to_server_check_troubles(void);
char send_info_to_server(void);
char wait_for_http_response(EthernetClient &client);
void ServerListenLoop(int count);
void ServerListen(void);
char filterDevice(void);
char pingDevice(void);

//Prototypes configuration-functions
void write_EEPROM(int startstorage, byte *value, int valuesize);
void write_EEPROM(int startstorage, char *value, int valuesize);
void write_EEPROM(int startstorage, byte value);
void read_EEPROM(int startstorage, byte *value, int valuesize);
void read_EEPROM(int startstorage, char *value, int valuesize);
byte read_EEPROM(int startstorage);
void GetString(char *buf, int bufsize);
byte GetNumber(void);
void GetIP(byte *IP);
void GetMAC(byte *MAC);
void startConfiguration(void);
void manualIPConfig(void);

//Prototypes global functions
#ifdef SHOW_MEMORY
  int freeRam(void);
#endif

#ifdef LOG_TO_SD
  void init_SD(bool reinit = 0);
  void start_SD_Log(void);
  void end_SD_Log(void);
  void set_next_log_filename(char *FileVar);
  File logfile;
  char SDfileName[11];
  char tmpfileName[11];
  bool SDfailed;

  #ifdef LOG_TO_SD_AND_SERIAL
    #define LOG_PRINT( ... ) Serial.print( __VA_ARGS__ ); start_SD_Log(); ((SDfailed == 0) ? logfile.print( __VA_ARGS__ ) : 0); end_SD_Log()
    #define LOG_PRINT_LN( ... ) Serial.println( __VA_ARGS__ ); start_SD_Log(); logfile.println( __VA_ARGS__ ); end_SD_Log()
  #else
    #define LOG_PRINT( ... ) start_SD_Log(); ((SDfailed == 0) ? logfile.print( __VA_ARGS__ ) : 0); end_SD_Log()
    #define LOG_PRINT_LN( ... ) start_SD_Log(); logfile.println( __VA_ARGS__ ); end_SD_Log()
  #endif
#else
  #define LOG_PRINT( ... ) Serial.print( __VA_ARGS__ )
  #define LOG_PRINT_LN( ... ) Serial.println( __VA_ARGS__ )
#endif



//________________________Global declarations______________________________
const char string_format_ip[] = ", format \"000.111.222.333\": ";
const char newline[] = "\n";
byte tries = 0;
byte tries_getNetworkName = 0;
byte countOfflineDevices = 0;

#define SERVER_URL "kolchose.org"
#define SERVER_PATH "/autarc_lan_user_stats/03/\?"
#define SERVER_ADD_URI "/ping_result/add"
#define SERVER_STATS_URI "/stats/network/"
#define SERVER_DEVICE_STATS_URI1 "/network/"
#define SERVER_DEVICE_STATS_URI2 "/device/"
#define SERVER_DEVICE_STATS_URI3 "/info"
#define SERVER_GET_ID_URI "/networks/list"
#define SERVER_SET_NAME_URI "/device/name"
#define SERVER_RESPONSE_TIMEOUT_MS 5000

char VersionNR[] = "1.6";  //TODO: Automatically?
#define MAX_DEVICES_INFO 5

byte offlineIP[MAX_DEVICES_INFO][4];
unsigned long timeScanned[MAX_DEVICES_INFO];

byte currIP[4];
byte currMAC[6];
unsigned long timeDeviceFound;

// Ping library configuration
SOCKET pingSocket              = 0;
ICMPPing ping(pingSocket, 0);
#ifndef ICMPPING_ASYNCH_ENABLE
#error "Asynchronous functions only available if ICMPPING_ASYNCH_ENABLE is defined -- see ICMPPing.h"
#endif

EthernetServer server(80);

//_________________________________Setup_____________________________________________
void setup() {
  int configuration;
  delay(1000);
  Serial.begin(115200);
  #ifdef LOG_TO_SD
    init_SD();
    #ifdef LOG_TO_SD_AND_SERIAL
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(F("The complete log output will also be stored on SD"));
      #else
        LOG_PRINT_LN(F("The complete log output will also be stored on SD"));
      #endif
    #else
      //TODO! Check, why?!
      Serial.println(F("The complete log will be stored on SD, so you can't use the Serial monitor even not for configuration."));
    #endif
  #endif
  #ifdef SEND_HARDWARE_TO_SERVER
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("Hardware devices will be send to the server"));
    #else
      LOG_PRINT_LN(F("Hardware devices will be send to the server"));
    #endif
  #else
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("Hardware devices won't be send to the server"));
    #else
      LOG_PRINT_LN(F("Hardware devices won't be send to the server"));
    #endif
  #endif
  
  #ifdef SHOW_MEMORY
    LOG_PRINT(F("Free Arduino Memory in bytes (startup): "));
    LOG_PRINT_LN(freeRam());
  #endif

  
  //________________________Configuration of the board______________________________
  #ifdef INCREASE_LOG_SPEED
    print_message(F("Press any key start configuration"));
  #else
    LOG_PRINT(F("Press any key start configuration"));
  #endif
  for (char i = 0; i < 3 and Serial.available() <= 0; i++) {
    delay(1000);
    //Todo: Change to print_message_ln() function
    LOG_PRINT(".");
  }

  configuration = Serial.read();
  if (configuration >= 0) {
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("Starting configuration"));
    #else
      LOG_PRINT_LN(F("Starting configuration"));
    #endif
    startConfiguration();

  }
  else {
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("no configuration"));
    #else
      LOG_PRINT_LN(F("no configuration"));
    #endif
  }

  //_____________________Loading the values for the board__________________________
  if (read_EEPROM(0) != 1) {
    //use default values:
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("No configuration found. Using default values"));
    #else
      LOG_PRINT_LN(F("No configuration found. Using default values"));
    #endif
    Load_Default_Config();
  }
  else {
    //Read values from EEPROM:
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("Load configuration from EEPROM."));
    #else
      LOG_PRINT_LN(F("Load configuration from EEPROM."));
    #endif
    read_EEPROM(1, mac_shield , sizeof(mac_shield));
    read_EEPROM(7, ip_shield , sizeof(ip_shield));
    read_EEPROM(11, gateway , sizeof(gateway));
    read_EEPROM(15, subnet , sizeof(subnet));
    useDhcp = read_EEPROM(19);
    pingrequest = read_EEPROM(20);
    useSubnetting = read_EEPROM(21);
    read_EEPROM(22, start_ip , sizeof(start_ip));
    read_EEPROM(26, end_ip , sizeof(end_ip));
    read_EEPROM(30, NetworkName , sizeof(NetworkName));
    read_EEPROM(40, dnsSrv , sizeof(dnsSrv));
    retryHost = read_EEPROM(44);
    read_EEPROM(45, NetworkPwd , sizeof(NetworkPwd));
  }


  //________________________Initialising of the board______________________________
  print_message_ln(F("Try to get IP address..."));
  print_message(F(" MAC address of shield: "));
  print_message_ln(mac_to_char(mac_shield));
  
  startConnection();
  printConnectionDetails();

  #ifdef WITH_ESCAPE_SEQUENCE
    print_message(F("Visit http:\/\/"));
  #else
    print_message(F("Visit http://"));
  #endif
  print_message(ip_to_char(ip_shield));
  print_message_ln(F("/ with your browser to add a name to your devices."));
  
  #ifdef WITH_ESCAPE_SEQUENCE
    print_message(F("Check out http:\/\/"));
  #else
    print_message(F("Check out http://"));
  #endif
  print_message(SERVER_URL);
  print_message(SERVER_PATH);
  print_message(SERVER_STATS_URI);
  print_message(NetworkName);
  print_message_ln(F(" to see your stats!"));
  
  print_message_ln(F("Starting server"));
  server.begin();


  readSubnettingIP();

  print_message(newline);
  print_message(F("Starting loop trough IP range "));
  print_message(ip_to_char(start_ip));
  print_message(F(" - "));
  print_message_ln(ip_to_char(end_ip));
}

//___________________________Scan the network_________________________________
void loop() {
  char filterResult;

  #ifdef SHOW_MEMORY
    LOG_PRINT(F("Free Arduino Memory in bytes (start loop): "));
    LOG_PRINT_LN(freeRam());
  #endif
  for (int b = 0; b < 4; b++) {
    currIP[b] = start_ip[b];
  }

  while (1) {
    if (currIP[1] <= end_ip[1]) {
      if (currIP[2] <= end_ip[2]) {
        if (currIP[3] <= end_ip[3]) {
          filterResult = filterDevice();
          if (filterResult == 1) {
            //Device is Arduino
            print_message(F("Arduino on IP "));
            print_message_ln(ip_to_char(currIP));
            
            #ifdef SEND_HARDWARE_TO_SERVER
              //Set currMAC = MAC of Arduino so that it will be send to the statistic server
              for (int copymac = 0; copymac < 6; copymac++) {
                currMAC[copymac] = mac_shield[copymac];
              }
              send_info_to_server_troublehandler();
            #endif
          }
          else {
            //free, gateway or dnsSrv
            if (pingDevice() == 1) {
              timeDeviceFound = millis();
              if (filterResult == 0) {
                //"Normal" Device
                #ifdef INCREASE_LOG_SPEED
                  print_message(F("Device"));
                #else
                  LOG_PRINT(F("Device"));
                #endif
              }
              else {
                if (filterResult == 2) {
                  //Device is Gateway
                  #ifdef INCREASE_LOG_SPEED
                    print_message(F("Gateway"));
                  #else
                    LOG_PRINT(F("Gateway"));
                  #endif
                }
                else if (filterResult == 4) {
                  //Device is DNS-Server
                  #ifdef INCREASE_LOG_SPEED
                    print_message(F("DNS-Server"));
                  #else
                    LOG_PRINT(F("DNS-Server"));
                  #endif
                }
                else if (filterResult == 6) {
                  //Device is Gateway and also DNS-Server
                  #ifdef INCREASE_LOG_SPEED
                    print_message(F("Gateway and DNS-Server"));
                  #else
                    LOG_PRINT(F("Gateway and DNS-Server"));
                  #endif
                }
              }
              //Device name is printed above with print_message()
              print_message(F(" found on IP "));
              print_message(ip_to_char(currIP));
              print_message(F(" MAC: "));
              print_message_ln(mac_to_char(currMAC));
              
              if (filterResult == 0) {
                send_info_to_server_troublehandler();
              }
              else {
                #ifdef SEND_HARDWARE_TO_SERVER
                    send_info_to_server_troublehandler();
                #endif
              }
            }
            else {
              print_message(F("No (pingable) device on IP "));
              print_message_ln(ip_to_char(currIP));

              boolean offlineAdded = false;
              if (countOfflineDevices == MAX_DEVICES_INFO) {
                send_info_to_server_troublehandler();
              }

              if (countOfflineDevices < MAX_DEVICES_INFO) {
                offlineIP[countOfflineDevices][0] = currIP[0];
                offlineIP[countOfflineDevices][1] = currIP[1];
                offlineIP[countOfflineDevices][2] = currIP[2];
                offlineIP[countOfflineDevices][3] = currIP[3];
                timeScanned[countOfflineDevices] = millis();
                countOfflineDevices++;
                offlineAdded = true;
              }
              else {
                print_message_ln(F("Offline batch is still pending; this IP cannot be buffered."));
              }

              if (offlineAdded && countOfflineDevices == MAX_DEVICES_INFO) {
                //number of max offline devices reached -> send info to server
                #ifdef INCREASE_LOG_SPEED
                  print_message_ln(F("Max offline devices reached. Sending devices to server."));
                #else
                  LOG_PRINT_LN(F("Max offline devices reached. Sending devices to server."));
                #endif
                //"Normal" Device
                send_info_to_server_troublehandler();
              }
            }
          }
          //Device send to Server, so reset the Mac Adress that it can not appear twice
          for (int macreset = 0; macreset < 6; macreset++) {
            currMAC[macreset] = 0x00;
          }
          ServerListenLoop(4);  //TODO: Check Value: maybe * 1000 //Attention! Also neccessary although we call in ping-waiting-loop! Loop is only reached from online devices!
          currIP[3]++;
        }
        else {
          currIP[3] = start_ip[3];
          currIP[2]++;
        }
      }
      else {
        currIP[2] = start_ip[2];
        currIP[1]++;
      }
    }
    else {
      break; // Exit Loop
    }
  }
  #ifdef SHOW_MEMORY
    LOG_PRINT(F("Free Arduino Memory in bytes (end loop): "));
    LOG_PRINT_LN(freeRam());
  #endif
  print_message_ln(F("Restart loop"));
  readSubnettingIP();  //Important if Subnet of the board has changed
}


//_________________________________Configuration functions______________________________________

//EEPROM
// Storenumber |    Variable   | Size
//-----------------------------------
//  0          | configured    | 1
//  1 -  6     | mac_shield    | 6
//  7 - 10     | ip_shield     | 4
// 11 - 14     | gateway       | 4
// 15 - 18     | subnet        | 4
// 19          | useDhcp       | 1
// 20          | pingrequest   | 1
// 21          | useSubnetting | 1
// 22 - 25     | start_ip      | 4
// 26 - 29     | end_ip        | 4
// 30 - 35     | NetworkName   | 6
// 40 - 43     | dnsSrv        | 4
// 44          | retryHost     | 1
// 45 - 51     | NetworkPwd    | 7
// 52 - 53     | actualLogNr   | 2


void write_EEPROM(int startstorage, byte *value, int valuesize) {
  for (int i = 0; i < valuesize; i++) {
    EEPROM.write(i + startstorage, value[i]);
  }
}

void write_EEPROM(int startstorage, char *value, int valuesize) {
  for (int i = 0; i < valuesize; i++) {
    EEPROM.write(i + startstorage, value[i]);
  }
}

void write_EEPROM(int startstorage, byte value) {
  EEPROM.write(startstorage, value);
}


void read_EEPROM(int startstorage, byte *value, int valuesize) {
  for (int i = 0; i < valuesize; i++) {
    value[i] = EEPROM.read(i + startstorage);
  }
}

void read_EEPROM(int startstorage, char *value, int valuesize) {
  for (int i = 0; i < valuesize; i++) {
    value[i] = EEPROM.read(i + startstorage);
  }
}

byte read_EEPROM(int startstorage) {
  return EEPROM.read(startstorage);
}


void GetString(char *buf, int bufsize) {
  int i;
  char ch;
  for (i = 0; ; ++i) {
    while (Serial.available() == 0); // wait for character to arrive
    ch = Serial.read();
    //TODO: Change to print_message function
    LOG_PRINT(ch);
    if (ch == '\r') {
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(newline);
      #else
        LOG_PRINT_LN(newline);
      #endif
      break;
    }
    else if (ch == '\n') {
      //Ignore new-line
      i--;
    }
    else if (ch == 8) {
      //Backspace
      if (i >= 1) {
        i = i - 2;
      }
    }
    else {
      if (i < bufsize - 1) {
        buf[i] = ch;
        buf[i + 1] = 0; // 0 string terminator
      }
    }
  }
}

byte GetNumber(void) {
  char input[2];
  GetString(input, sizeof(input));
  return atoi(input);
}

void GetIP(byte *IP) {
  char input[16];
  GetString(input, sizeof(input));

  char *i;
  IP[0] = atoi(strtok_r(input, ".", &i));
  IP[1] = atoi(strtok_r(NULL, ".", &i));
  IP[2] = atoi(strtok_r(NULL, ".", &i));
  IP[3] = atoi(strtok_r(NULL, ".", &i));
}

void GetMAC(byte *MAC) {
  char input[18];
  GetString(input, sizeof(input));

  char *i;
  MAC[0] = strtol(strtok_r(input, ":", &i), NULL, 16);
  MAC[1] = strtol(strtok_r(NULL, ":", &i), NULL, 16);
  MAC[2] = strtol(strtok_r(NULL, ":", &i), NULL, 16);
  MAC[3] = strtol(strtok_r(NULL, ":", &i), NULL, 16);
  MAC[4] = strtol(strtok_r(NULL, ":", &i), NULL, 16);
  MAC[5] = strtol(strtok_r(NULL, ":", &i), NULL, 16);
}

void startConfiguration(void) {
  byte easyConfig;
  #ifdef INCREASE_LOG_SPEED
    print_message_ln(F("Load default configuration (0 = no): "));
  #else
    LOG_PRINT_LN(F("Load default configuration (0 = no): "));
  #endif
  if (GetNumber() == 0) {
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("Easy configuration? (0 = no): "));
    #else
      LOG_PRINT_LN(F("Easy configuration? (0 = no): "));
    #endif
    easyConfig = GetNumber();
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("MAC Board, format \"00:00:00:00:00:00\": "));
    #else
      LOG_PRINT_LN(F("MAC Board, format \"00:00:00:00:00:00\": "));
    #endif
    GetMAC(mac_shield);
    print_message(newline);
    print_message(mac_to_char(mac_shield));
    print_message_ln(newline);

    if (easyConfig == 0) {
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(F("Use DHCP (0 = no): "));
      #else
        LOG_PRINT_LN(F("Use DHCP (0 = no): "));
      #endif
      useDhcp = GetNumber();
      if (useDhcp == 0) {
        #ifdef INCREASE_LOG_SPEED
          print_message_ln(F("Don't use DHCP"));
        #else
          LOG_PRINT_LN(F("Don't use DHCP"));
        #endif
        manualIPConfig();
      }
      else {
        #ifdef INCREASE_LOG_SPEED
          print_message_ln(F("Use DHCP"));
        #else
          LOG_PRINT_LN(F("Use DHCP"));
        #endif
        tryDHCP();
      }
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(F("Use Subnetting (0 = no): "));
      #else
        LOG_PRINT_LN(F("Use Subnetting (0 = no): "));
      #endif
      useSubnetting = GetNumber();
      if (useSubnetting == 0) {
        print_message_ln(F("Don't use Subnetting"));
        print_message(F("Start IP for scan"));
        print_message_ln(string_format_ip);
        GetIP(start_ip);
        print_message(newline);
        print_message_ln(ip_to_char(start_ip));
        print_message_ln("");

        print_message(F("End IP for scan"));
        print_message_ln(string_format_ip);

        GetIP(end_ip);
        print_message(newline);
        print_message_ln(ip_to_char(end_ip));
        print_message_ln("");
      }
      else {
        #ifdef INCREASE_LOG_SPEED
          print_message_ln(F("Use Subnetting\n"));
        #else
          LOG_PRINT_LN(F("Use Subnetting\n"));
        #endif
      }
      LOG_PRINT_LN(F("Number of ping-requests: "));
      pingrequest = GetNumber();
      LOG_PRINT(F("Number of ping-requests: "));
      LOG_PRINT_LN(pingrequest);
      LOG_PRINT_LN(F("Number of server retries: "));

      retryHost = GetNumber();
      LOG_PRINT(F("Number of server retries: "));
      LOG_PRINT_LN(retryHost);
      
    }
    else {
      tryDHCP();
      useSubnetting = 1;
      pingrequest = 1;
      retryHost = 2;
    }
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("Register Arduino online? (0 = no): "));
    #else
      LOG_PRINT_LN(F("Register Arduino online? (0 = no): "));
    #endif
    if (GetNumber() == 0) {
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(F("Network Name (5 chars): "));
      #else
        LOG_PRINT_LN(F("Network Name (5 chars): "));
      #endif
      GetString(NetworkName, sizeof(NetworkName));
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(NetworkName);
        print_message_ln(F("Network Password (6 chars): "));
      #else
        LOG_PRINT_LN(NetworkName);
        LOG_PRINT_LN(F("Network Password (6 chars): "));
      #endif
      GetString(NetworkPwd, sizeof(NetworkPwd));
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(NetworkPwd);
      #else
        LOG_PRINT_LN(NetworkPwd);
      #endif
    }
    else {
      getNetworkName();
    }

    //Store settings and set configured = 1 in EEPROM
    write_EEPROM(7, ip_shield , sizeof(ip_shield));
    write_EEPROM(11, gateway , sizeof(gateway));
    write_EEPROM(15, subnet , sizeof(subnet));
    write_EEPROM(40, dnsSrv , sizeof(dnsSrv));
    write_EEPROM(1, mac_shield , sizeof(mac_shield));
    write_EEPROM(30, NetworkName , sizeof(NetworkName));
    write_EEPROM(19, useDhcp);
    write_EEPROM(21, useSubnetting);
    write_EEPROM(22, start_ip , sizeof(start_ip));
    write_EEPROM(26, end_ip , sizeof(end_ip));
    write_EEPROM(20, pingrequest);
    write_EEPROM(44, retryHost);

    write_EEPROM(45, NetworkPwd , sizeof(NetworkPwd));

    write_EEPROM(0, 1);
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("\nAll values have been stored!"));
      print_message_ln(F("Configuration finished\n"));
    #else
      LOG_PRINT_LN(F("\nAll values have been stored!"));
      LOG_PRINT_LN(F("Configuration finished\n"));
    #endif

  }
  else {
    //Delete settings and set configured = 0 in EEPROM
    write_EEPROM(0, 0);
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("Default configuration loaded\n"));
    #else
      LOG_PRINT_LN(F("Default configuration loaded\n"));
    #endif
  }
}

void manualIPConfig(void) {
  print_message(F("IP Board"));
  print_message_ln(string_format_ip);
  GetIP(ip_shield);
  print_message(newline);
  print_message_ln(ip_to_char(ip_shield));
  print_message_ln("");

  print_message(F("IP Gateway"));
  print_message_ln(string_format_ip);
  GetIP(gateway);
  print_message(newline);
  print_message_ln(ip_to_char(gateway));
  print_message_ln("");

  print_message(F("Subnetmask"));
  print_message_ln(string_format_ip);
  GetIP(subnet);
  print_message(newline);
  print_message_ln(ip_to_char(subnet));
  print_message_ln("");

  print_message(F("IP DNS-Server"));
  print_message_ln(string_format_ip);
  GetIP(dnsSrv);
  print_message(newline);
  print_message_ln(ip_to_char(dnsSrv));
  print_message_ln("");
}


//_________________________________IP functions______________________________________
void print_message(const char *message) {
  LOG_PRINT(message);
}

void print_message(const __FlashStringHelper *message) {
  LOG_PRINT(message);
}

void print_message_ln(const char *message) {
  LOG_PRINT_LN(message);
}

void print_message_ln(const __FlashStringHelper *message) {
  LOG_PRINT_LN(message);
}

char* ip_to_char(byte ip[4]) {
  //Convert ip address byte to chararray
  unsigned char n;
  char m;
  unsigned char p = 0;
  unsigned char add;
  unsigned char val;
  const char numchars[] = "0123456789ABCDEF"; // Numcharset

  for (n=0; n<=3; n++) {
    val = ip[n];
    if (val > 99) {
      add = 2;
    }
    else if (val > 9) {
      add = 1;
    }
    else {
      add = 0;
    }
    
    for (m = add;m>=0;m--) {
      return_ip_to_char[p + m] = numchars[val % 10];
      val /= 10;
    }
    p = p + 2 + add;

    return_ip_to_char[p - 1] = '.';
  }
  return_ip_to_char[p - 1] = '\0';
  return return_ip_to_char;
}

char* mac_to_char(byte mac[6]) {
  //Convert mac address byte to chararray
  //Same as sprintf(return_mac, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  int n = 0;
  int m = 0;
  const char hexchars[] = "0123456789ABCDEF"; // Hexcharset

  for (n=0; n<=5; n++) {
    return_mac_to_char[m] = hexchars[mac[n] >> 4 & 0xF];
    return_mac_to_char[m + 1] = hexchars[mac[n] & 0xF];
    if (m < 15) {
      return_mac_to_char[m + 2] = ':';
      m = m + 3;
    }
  }
  return_mac_to_char[17] = '\0';
  return return_mac_to_char;
}

void readSubnettingIP(void) {
  //Set start_ip and end_ip if subnetting is choosed
  if (useSubnetting != 0) {
    for (byte i = 0; i < 4; i++) {
      start_ip[i]   = ip_shield[i] & subnet[i];
      end_ip[i]     = ip_shield[i] | ~subnet[i];
      if (end_ip[i] == 255) {
        end_ip[i] = 254;
      }
    }
    if (start_ip[3] == 0) {
      start_ip[3] = 1;
    }
  }
}

char tryDHCP(void) {
  #ifdef INCREASE_LOG_SPEED
    print_message_ln(F("Testing DHCP..."));
  #else
    LOG_PRINT_LN(F("Testing DHCP..."));
  #endif
  if (Ethernet.begin(mac_shield) == 0) {
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("  DHCP failed!"));
      print_message_ln(F("You have to configurate the connection settings manual:"));
    #else
      LOG_PRINT_LN(F("  DHCP failed!"));
      LOG_PRINT_LN(F("You have to configurate the connection settings manual:"));
    #endif
    useDhcp = 0;
    manualIPConfig();
  }
  else {
    //DHCP possible
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("DHCP successful"));
    #else
      LOG_PRINT_LN(F("DHCP successful"));
    #endif
    useDhcp = 1;
    readConnectionValues();
  }
}

char filterDevice(void) {
  char check_shield = 0;
  char check_gateway = 0;
  char check_dnsSrv = 0;

  for (char i = 3; i >= 0; i--) {
    if (currIP[i] == ip_shield[i]) {
      check_shield++;
      if (currIP[i] == gateway[i]) {
        check_gateway++;
      }
      if (currIP[i] == dnsSrv[i]) {
        check_dnsSrv++;
      }
    }
    else if (currIP[i] == gateway[i]) {
      check_gateway++;
      if (currIP[i] == dnsSrv[i]) {
        check_dnsSrv++;
      }
    }
    else if (currIP[i] == dnsSrv[i]) {
      check_dnsSrv++;
    }
    else {
      return 0;
      break;
    }
  }

  char check_result = 0;
  if (check_shield == 4) {
    check_result++;
  }
  else {
    if (check_gateway == 4) {
      check_result += 2;
    }
    if (check_dnsSrv == 4) {
      check_result += 4;
    }
  }
  return check_result;
}

char pingDevice(void) {
  ICMPEchoReply echoResult;

  if (! ping.asyncStart(currIP, pingrequest, echoResult)) {
    //Can't send ping - so the device is not available
    return 0;
  }
  
  while (! ping.asyncComplete(echoResult))
  {
    //handle stuff during we wait for the ping result
    //Attention! Only when we wait for the ping reply! If the device is offline we won't get into this loop!
    ServerListenLoop(1);  //TODO: Check if we get in troubles because the Ethernet-Controller have to handle the ping and the Server thing... 
  }

  if (echoResult.status == SUCCESS) {
    // We found a device!
    #ifdef SHOW_MEMORY
      LOG_PRINT(F("Free Arduino Memory in bytes (device found): "));
      LOG_PRINT_LN(freeRam());
    #endif
    for (int mac = 0; mac < 6; mac++) {
      currMAC[mac] = echoResult.MACAddressSocket[mac];
    }
    return 1;
  }
  else {
    // It's not responding / We have an other problem with this device
    return 0;
  }  
}

void getNetworkName(void) {
  startConnection();
  EthernetClient client;

  if (connect_getNetworkName(client) == 1) {
    int i = 0;
    char tmpc;
    char startJSON = 0;
    char varNameChar[7];
    char network_name[13] = "network_name";
    char network_password[17] = "network_password";
    char startName = 0;
    char startVarValue = 0;

    // if there are incoming bytes available
    // from the server, read them and print them:
    while (client.connected())
    {
      if (client.available()) {
        tmpc = client.read();

        if (tmpc == -1) {
          break;
        }
        else if (startJSON == 0 && tmpc == '{') {
          startJSON = 1;
        }
        else if (startJSON == 1 && tmpc == '}') {
          startJSON = 0;
        }
        else if (startJSON == 1) {
          if (tmpc == '"') {
            if (startName == 0) {
              startName = 1;
              i = 0;
            }
            else {
              startName = 0;
            }
          }
          else if (startName == 0 && tmpc == ':') {
            startVarValue = 1;
          }
          else if (startName == 0 && tmpc == ',') {
            startVarValue = 0;
          }
          else if (startName == 1) {
            if (startVarValue == 0) {
              if (i < (sizeof(varNameChar) - 1)) {
                varNameChar[i] = tmpc;
                varNameChar[i + 1] = '\0';
                i++;
              }
            }
            else {
              if (compare_CharArray(varNameChar, network_name, sizeof(varNameChar), sizeof(network_name)) == 1) {
                if (i < (sizeof(NetworkName) - 1)) {
                  NetworkName[i] = tmpc;
                  NetworkName[i + 1] = '\0';
                }
              }
              else if (compare_CharArray(varNameChar, network_password, sizeof(varNameChar), sizeof(network_password)) == 1) {
                if (i < (sizeof(NetworkPwd) - 1)) {
                  NetworkPwd[i] = tmpc;
                  NetworkPwd[i + 1] = '\0';
                }
              }
              //Attention: If you add a var > 6 chars, you have to change the space of the char array!
              i++;
            }
          }
        }
      }
    }

    // if the server is disconnected, stop the client:
    if (!client.connected()) {
      print_message(F("\n\n---\nYour account data:\n"));
      print_message(NetworkName);
      print_message(newline);
      print_message(NetworkPwd);
      print_message_ln(F("\n---\ndisconnecting."));
      client.stop();
    }
  }
  else {
    //Connection to HTTP-Server failed
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("Can't connect to HTTP-Server. Please try it later or restart the board."));
    #else
      LOG_PRINT_LN(F("Can't connect to HTTP-Server. Please try it later or restart the board."));
    #endif
    while (1) {
    }
  }
}

//TODO: Change function to save memory
char compare_CharArray(char *char1, char *char2, char sizechar1, char sizechar2) {
  for (byte i = 0; ; i++) {
    if (i >= sizechar1 || i >= sizechar2) {
      return 0;
    }
    else {
      if (char1[i] != char2[i]) {
        return 0;
      }
      if (char1[i] == '\0') {
        break;
      }
      else if (char2[i] == '\0') {
        break;
      }
    }
  }
  return 1;
}

char connect_getNetworkName(EthernetClient &client) {
  byte maxAttempts = retryHost;
  if (maxAttempts > 3) {
    maxAttempts = 3;
  }

  for (byte attempt = 0; attempt <= maxAttempts; attempt++) {
    if (client.connect(SERVER_URL, 80) == 1) {
      print_message(F("Connected to HTTP Server"));
      print_message_ln(SERVER_URL);

      // Make a HTTP request:
      client.print(F("GET "));
      client.print(SERVER_PATH);
      client.print(F(SERVER_GET_ID_URI));
      client.println(F(" HTTP/1.1"));
      client.print(F("Host: "));
      client.println(SERVER_URL);
      client.print(F("User-Agent: Autarc_LAN_User_Stats "));
      client.println(VersionNR);
      client.println(F("Connection: close"));
      client.println();

      print_message_ln(client.status());
      if (wait_for_http_response(client) == 1) {
        return 1;
      }
    }

    print_message_ln(F("NOT connected to HTTP Server\n"));
    print_message_ln(client.status());
    client.stop();
    if (attempt < maxAttempts) {
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(F("Retry to connect..."));
      #else
        LOG_PRINT_LN(F("Retry to connect..."));
      #endif
      ServerListenLoop(4000);
    }
    else {
      return 0;
    }
  }
  return 0;
}

void startConnection(void) {
  if (useDhcp == 0) {
    Ethernet.begin(mac_shield, ip_shield, dnsSrv, gateway, subnet);
    readConnectionValues();
  }
  else {
    if (Ethernet.begin(mac_shield) == 0) {
      if (renewDHCP() == 0) {
        #ifdef INCREASE_LOG_SPEED
          print_message_ln(F("DHCP failed!"));
          print_message_ln(F("Trying to reconnect in 20 seconds..."));
        #else
          LOG_PRINT_LN(F("DHCP failed!"));
          LOG_PRINT_LN(F("Trying to reconnect in 20 seconds..."));
        #endif
        delay(20000);
        startConnection();
      }
    }
    else {
      readConnectionValues();
    }
  }
}

char renewDHCP(void) {
  delay(50);
  int result = Ethernet.maintain();
  delay(150);
  if (result == 2) {
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("DHCP renewed"));
    #else
      LOG_PRINT_LN(F("DHCP renewed"));
    #endif
    readConnectionValues();
    return 1;
  }
  else if (result == 4) {
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("DHCP rebind"));
    #else
      LOG_PRINT_LN(F("DHCP rebind"));
    #endif
    return 1;
  }
  else {
    return 0;
  }
}

void readConnectionValues(void) {
  for (byte i = 0; i < 4; i++) {
    ip_shield[i] = Ethernet.localIP()[i], DEC;
    gateway[i] = Ethernet.gatewayIP()[i], DEC;
    subnet[i] = Ethernet.subnetMask()[i], DEC;
    dnsSrv[i] = Ethernet.dnsServerIP()[i], DEC;
  }
}

void printConnectionDetails(void) {
  print_message(F(" Address assigned?\n "));
  print_message_ln(ip_to_char(ip_shield));
  print_message(" ");
  print_message_ln(ip_to_char(subnet));
  print_message(" ");
  print_message_ln(ip_to_char(gateway));
  print_message_ln(F("Setup complete\n"));
  #ifdef SHOW_MEMORY
    LOG_PRINT(F("Free Arduino Memory in bytes (setup complete): "));
    LOG_PRINT_LN(freeRam());
  #endif
}

char wait_for_http_response(EthernetClient &client) {
  unsigned long responseStart = millis();
  char responseLine[48];
  byte responseLength = 0;

  while (millis() - responseStart < SERVER_RESPONSE_TIMEOUT_MS) {
    if (client.available()) {
      char responseChar = client.read();
      if (responseChar == '\n' || responseChar == '\r') {
        if (responseLength > 0) {
          responseLine[responseLength] = '\0';
          if (strstr(responseLine, " 200 ") != NULL ||
              strstr(responseLine, " 200") != NULL ||
              strstr(responseLine, " 204 ") != NULL ||
              strstr(responseLine, " 204") != NULL) {
            return 1;
          }
          break;
        }
      }
      else if (responseLength < sizeof(responseLine) - 1) {
        responseLine[responseLength++] = responseChar;
      }
    }

    if (!client.connected() && !client.available()) {
      break;
    }
    ServerListenLoop(1);
  }

  return 0;
}

byte send_info_to_server_troublehandler(void) {
  return send_info_to_server_check_troubles();
}

byte send_info_to_server_check_troubles(void) {
  byte maxAttempts = retryHost;
  if (maxAttempts > 3) {
    maxAttempts = 3;
  }

  for (byte attempt = 0; attempt <= maxAttempts; attempt++) {
    if (send_info_to_server() == 1) {
      tries = 0;
      return 1;
    }

    //Connection to HTTP-Server failed -> ping gateway
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("Connection to HTTP-Server failed"));
    #else
      LOG_PRINT_LN(F("Connection to HTTP-Server failed"));
    #endif
    ICMPEchoReply echoReplyGateway = ping(gateway, pingrequest);
    if (echoReplyGateway.status == SUCCESS) {
      // Gateway response -> HTTP-Server offline?
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(F("HTTP-Server may be broken. Trying again in 5 seconds."));
      #else
        LOG_PRINT_LN(F("HTTP-Server may be broken. Trying again in 5 seconds."));
      #endif
      ServerListenLoop(5000);
    }
    else {
      // Gateway also not available -> Connection problem -> Try to reconnect
      #ifdef INCREASE_LOG_SPEED
        print_message_ln(F("Connection error! Trying to start new connection..."));
      #else
        LOG_PRINT_LN(F("Connection error! Trying to start new connection..."));
      #endif
      startConnection();
      printConnectionDetails();
    }
  }

  tries = 0;
  print_message_ln(F("Server retry limit reached. Continuing with the next scan."));
  return 0;
}


char send_info_to_server(void) {
  renewDHCP();

  EthernetClient client;
  #ifdef SHOW_MEMORY
    LOG_PRINT(F("Free Arduino Memory in bytes (send info): "));
    LOG_PRINT_LN(freeRam());
  #endif
  if (client.connect(SERVER_URL, 80) == 1) {
    tries = 0;
    unsigned long timeDifference;

    print_message(F("Connected to HTTP Server "));
    print_message(SERVER_URL);
    print_message(SERVER_PATH);
    print_message_ln(SERVER_ADD_URI);

// Prepare request JSON in a fixed-size buffer to avoid Arduino String heap fragmentation.
    char content_buffer[256];
    int content_position = snprintf(content_buffer, sizeof(content_buffer),
                                     "{\"network_name\":\"%s\",\"online\":[", NetworkName);
    if (content_position < 0) {
      content_position = sizeof(content_buffer) - 1;
    }
    if (countOfflineDevices != MAX_DEVICES_INFO &&
        content_position < (int)sizeof(content_buffer) - 1) {
      if ((millis() - timeDeviceFound) < 0) {
        //consider overflow of time since arduino runs (after ~50 days)
        timeDifference = (millis() - timeDeviceFound + 4294967295 + 1) / 1000;
      }
      else {
        timeDifference = (millis() - timeDeviceFound) / 1000;
      }
      content_position += snprintf(content_buffer + content_position,
                                   sizeof(content_buffer) - content_position,
                                   "{\"ip\":\"%s\",\"t\":%lu,\"mac\":\"%s\"}",
                                   ip_to_char(currIP), timeDifference, mac_to_char(currMAC));
    }

    content_position += snprintf(content_buffer + content_position,
                                 sizeof(content_buffer) - content_position,
                                 "],\"offline\":[");
    byte tmpSendOffline;
    for (tmpSendOffline = 0; tmpSendOffline < countOfflineDevices && content_position < (int)sizeof(content_buffer); tmpSendOffline++) {
      if (tmpSendOffline != 0) {
        content_position += snprintf(content_buffer + content_position,
                                     sizeof(content_buffer) - content_position,
                                     ",");
      }
      if ((millis() - timeScanned[tmpSendOffline]) < 0) {
        //consider overflow of time since arduino runs (after ~50 days)
        timeDifference = (millis() - timeScanned[tmpSendOffline] + 4294967295 + 1) / 1000;
      }
      else {
        timeDifference = (millis() - timeScanned[tmpSendOffline]) / 1000;
      }
      content_position += snprintf(content_buffer + content_position,
                                   sizeof(content_buffer) - content_position,
                                   "{\"ip\":\"%s\",\"t\":%lu}",
                                   ip_to_char(offlineIP[tmpSendOffline]), timeDifference);
    }
    content_position += snprintf(content_buffer + content_position,
                                 sizeof(content_buffer) - content_position,
                                 "]}");
    
    // Make a HTTP request:
    client.print(F("POST "));
    client.print(SERVER_PATH);
    client.print(SERVER_ADD_URI);
    client.println(F(" HTTP/1.1"));
    //client.println("/ HTTP/1.1");
    client.print(F("Host: "));
    client.println(SERVER_URL);
    client.print(F("User-Agent: Autarc_LAN_User_Stats "));
    client.println(VersionNR);
    client.println(F("Connection: close"));
    // client.println(F("Content-Type: application/x-www-form-urlencoded;"));
    client.println(F("Content-Type: application/json; charset=UTF-8"));
    client.print(F("Content-Length: "));
    client.println((unsigned int)strlen(content_buffer));
    client.println(); // Important!
    client.println(content_buffer);

    print_message(F("Ethernet Client status: "));
    print_message_ln(client.status());

    if (wait_for_http_response(client) == 1) {
      countOfflineDevices = 0;
      tries = 0;
      client.stop();
      return 1;
    }

    print_message_ln(F("HTTP Server did not respond in time."));
    client.stop();
  }
  else {
    print_message_ln(F("NOT connected to HTTP Server\n\n"));
    print_message_ln(client.status());
    client.stop();
  }
  tries++;
  return 0;
}

void ServerListenLoop(int count) {
  //Not really nice, but it works...
  for (int i = 0; i < count; i++) {
      ServerListen();
      delay(1);
  }
}

void ServerListen(void) {
  // listen for incoming clients
  EthernetClient serverClient = server.available();
  if (serverClient) {
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("new client"));
    #else
      LOG_PRINT_LN(F("new client"));
    #endif
    // an http request ends with a blank line
    boolean currentLineIsBlank = true;
    while (serverClient.connected()) {
      if (serverClient.available()) {
        
        char c = serverClient.read();
        //Serial.write(c);  //prints the clients request

      #ifdef LOG_TO_SD
        if (c == 'G') {
          c = serverClient.read();
          if (c == 'E') {
            c = serverClient.read();
            if (c == 'T') {
              c = serverClient.read();
              if (c == ' ') {
                c = serverClient.read();
               if (c == '/') {
                 c = serverClient.read();
                 if (c == ' ') {
                   //no sub file -> show actual logfile
                   tmpfileName[4] = SDfileName[4];
                   tmpfileName[5] = SDfileName[5];
                 }
                 else {
                  //now recieve the filename
                  tmpfileName[4] = c;
                  char c = serverClient.read();
                  tmpfileName[5] = c;
                  //log file NR stored in tmpfileName
                 }
                 print_message(F("requested logfile: "));
                 print_message_ln(tmpfileName);
                 c = serverClient.read();
               }
              }
            }
          }
        }
      #endif
        // if you've gotten to the end of the line (received a newline
        // character) and the line is blank, the http request has ended,
        // so you can send a reply
        if (c == '\n' && currentLineIsBlank) {
          //Read the MAC of this device
          byte MACClient[6];
          W5100.readSnDHAR(1, MACClient);
          
          // send a standard http response header
          serverClient.println(F("HTTP/1.1 200 OK"));
          serverClient.println(F("Content-Type: text/html"));
          serverClient.println(F("Connection: close"));  // the connection will be closed after completion of the response
          serverClient.println(); // Important!
          serverClient.println(F("<!DOCTYPE HTML><html><head><title>Autarc-Lan-User-Stat - Enter device name</title><meta http-equiv='Content-Type' content='text/html; charset=UTF-8' />"));

          #ifdef WITH_ESCAPE_SEQUENCE
            serverClient.println(F("  <script src='http:\/\/code.jquery.com/jquery-1.10.1.min.js'></script>"));
          #else
            serverClient.println(F("  <script src='http://code.jquery.com/jquery-1.10.1.min.js'></script>"));
          #endif
          serverClient.print(F("<script type='text/javascript'>$(document).ready(function() {$('#go').on('click', function() {var formData = '{\"network_name\": \""));
          serverClient.print(NetworkName);
          serverClient.print(F("\",\"network_password\": \""));
          serverClient.print(NetworkPwd);
          serverClient.print(F("\",\"mac\": \""));
          serverClient.print(mac_to_char(MACClient));
          serverClient.println(F("\",\"name\": \"' + $('#name').val() + '\"}';"));
          serverClient.println(F("$.ajax({type: 'POST',"));
          
          #ifdef WITH_ESCAPE_SEQUENCE
            serverClient.print(F("url: 'http:\/\/"));
          #else
            serverClient.print(F("url: 'http://"));
          #endif
          
          serverClient.print(SERVER_URL);
          serverClient.print(SERVER_PATH);
          serverClient.print(F(SERVER_SET_NAME_URI));
          serverClient.println(F("', data: formData, success: function(){}, dataType: 'json', contentType: 'application/json; charset=UTF-8' });});})</script></head><body><div>"));
          #ifdef WITH_ESCAPE_SEQUENCE
            serverClient.print(F("		<a href='http:\/\/"));
          #else
            serverClient.print(F("		<a href='http://"));
          #endif
          serverClient.print(SERVER_URL);
          serverClient.print(SERVER_PATH);
          serverClient.print(F(SERVER_STATS_URI));
          serverClient.print(NetworkName);
          serverClient.println(F("'>Go to the network statistic</a><br><br>"));
          #ifdef WITH_ESCAPE_SEQUENCE
            serverClient.print(F("    <a href='http:\/\/"));
          #else
            serverClient.print(F("    <a href='http://"));
          #endif
          serverClient.print(SERVER_URL);
          serverClient.print(SERVER_PATH);
          serverClient.print(F(SERVER_DEVICE_STATS_URI1));
          serverClient.print(NetworkName);
          serverClient.print(F(SERVER_DEVICE_STATS_URI2));
          serverClient.print(mac_to_char(MACClient));
          serverClient.print(F(SERVER_DEVICE_STATS_URI3));
          serverClient.println(F("'>Go to the device statistic</a><br><br>"));
          
          serverClient.print(F("</div><div><br><br><p>Enter a name for the device that is vistiting this page:<br><input id='name' type='text'></p><p>Network Name:<br><input type='text' value='"));
          serverClient.print(NetworkName);
          serverClient.print(F("' readonly></p><p>MAC of Device:<br><input type='text' value='"));
          serverClient.print(mac_to_char(MACClient));
          serverClient.println(F("' readonly>"));
          #ifdef WITH_ESCAPE_SEQUENCE
            serverClient.print(F(" <a href='http:\/\/"));
          #else
            serverClient.print(F(" <a href='http://"));
          #endif
          serverClient.print(F("hwaddress.com?q="));
          serverClient.print(MACClient[0], HEX);    //TODO: Set leading Zero!
          serverClient.print(":");
          serverClient.print(MACClient[1], HEX);
          serverClient.print(":");
          serverClient.print(MACClient[2], HEX);
          serverClient.println(F("' target='_blank'>Vendor?</a></p><input type='button' id='go' value='Save device name'></input></form></div>"));

          #ifdef LOG_TO_SD
            serverClient.println(F("<br><br><div>"));
            serverClient.print(F("The current log file is <a href=\""));
            serverClient.print(SDfileName[4]);
            serverClient.print(SDfileName[5]);
            serverClient.print(F("\">"));
            serverClient.print(SDfileName);
            serverClient.println(F("</a>.<br>"));
            
//Todo: Maye enable SD  
            File fileToShow;
            fileToShow = SD.open(tmpfileName); //Load actual log file
            if (fileToShow) {
              serverClient.print(F("The requested log file ("));
              serverClient.print(tmpfileName);
              serverClient.println(F(") contains the following log:<br><textarea rows='50' cols='100'>"));
              while(fileToShow.available())
              {
                serverClient.write(fileToShow.read());  //send log file to client
              }
              fileToShow.close();
              serverClient.println(F("</textarea>"));
            }
            else {
              serverClient.print(F("The requested log file ("));
              serverClient.print(tmpfileName);
              serverClient.println(F(") doesn't exist!"));
            }
            
            serverClient.println(F("</div><br><div>Other log-files on SD:<br>"));

            if (SD.exists("log/")) {
                //Print all existing log files
                tmpfileName[4] = '0';
                tmpfileName[5] = '0';
                int i;
                serverClient.println(F("<ul>"));
                for (i=0;i<=99;i++) {
                  if (SD.exists(tmpfileName)) {
                    serverClient.print(F("<li><a href=\""));
                    serverClient.print(tmpfileName[4]);
                    serverClient.print(tmpfileName[5]);
                    serverClient.print(F("\">"));
                    serverClient.print(tmpfileName);
                    serverClient.println(F("</a></li>"));
                  }
                  set_next_log_filename(tmpfileName);
                }
                serverClient.println(F("</ul>"));
              }
              else {
                //no log directory
                serverClient.println(F("No logfiles found"));
              }
//Todo: Maybe disable SD      
            serverClient.println(F("</div>"));
          #endif
          
          serverClient.println(F("</body></html>"));
          break;
        }
        if (c == '\n') {
          // you're starting a new line
          currentLineIsBlank = true;
        }
        else if (c != '\r') {
          // you've gotten a character on the current line
          currentLineIsBlank = false;
        }
      }
    }
    // give the web browser time to receive the data
    delay(20);
    // close the connection:
    serverClient.stop();
    #ifdef INCREASE_LOG_SPEED
      print_message_ln(F("client disconnected"));
    #else
      LOG_PRINT_LN(F("client disconnected"));
    #endif
  }
}

#ifdef SHOW_MEMORY
  int freeRam(void) {
    extern int __heap_start, *__brkval; 
    int v; 
    return (int) &v - (__brkval == 0 ? (int) &__heap_start : (int) __brkval); 
  }
#endif

#ifdef LOG_TO_SD
  void init_SD(bool reinit) {
    SDfileName[0] = 'l';
    SDfileName[1] = 'o';
    SDfileName[2] = 'g';
    SDfileName[3] = '/';
    SDfileName[4] = '0';
    SDfileName[5] = '0';
    SDfileName[6] = '.';
    SDfileName[7] = 't';
    SDfileName[8] = 'x';
    SDfileName[9] = 't';
    SDfileName[10] = '\0';

    tmpfileName[0] = SDfileName[0];
    tmpfileName[1] = SDfileName[1];
    tmpfileName[2] = SDfileName[2];
    tmpfileName[3] = SDfileName[3];
    tmpfileName[4] = SDfileName[4];
    tmpfileName[5] = SDfileName[5];
    tmpfileName[6] = SDfileName[6];
    tmpfileName[7] = SDfileName[7];
    tmpfileName[8] = SDfileName[8];
    tmpfileName[9] = SDfileName[9];
    tmpfileName[10] = SDfileName[10];
        
    pinMode(10, OUTPUT);
    pinMode(4, OUTPUT);
    
    //activate SD
    digitalWrite(10, HIGH);  //turn off ETH
    digitalWrite(4, LOW);
    
      if (!SD.begin(4)) {
        Serial.println(F("Initializing of SD card failed! No log will be stored!"));
        SDfailed = 1;
      }
      else {
        Serial.println(F("SD card initialized"));
      }

      if (SD.exists("log/")) {
        //Check for existing files and set the actual log file to the continued one
        // if all 99 files exist, read actual log file from EEPROM
        int i;
        for (i=0;i<=99;i++) {
          if (SD.exists(SDfileName)) {
            set_next_log_filename(SDfileName);
          }
          else {
            break;
          }
        }
        if (i == 100) {
          //read actual log file from EEPROM and set SDfileName to the next in row
          #ifdef STORE_LOG_NR_EEPROM
            SDfileName[4] = read_EEPROM(52);
            SDfileName[5] = read_EEPROM(53);
            set_next_log_filename(SDfileName);
          #endif
          //delete the new file, if it exist (only case if all 99 files exist; so delete 00) or if next one from EEPROM exists
          SD.remove(SDfileName);
        }
        Serial.print(F("New logfile will be created: "));
        Serial.println(SDfileName);
        #ifdef STORE_LOG_NR_EEPROM
          write_EEPROM(52, SDfileName[4]);
          write_EEPROM(53, SDfileName[5]);
        #endif
      }
      else {
        SD.mkdir("log");
      }
      
      logfile = SD.open(SDfileName, FILE_WRITE);

      if (logfile) {
        SDfailed = 0;
        if (reinit == 0) {
          logfile.println(F("### Restart of board ###"));
        }
        else {
          logfile.println(F("--- Reinit of SD card ---"));
        }
        logfile.close();
      }
      else {
        SDfailed = 1;
        Serial.println(F("Can't write to SD card! No log will be stored!"));
      }
      
    if (reinit == 0) {
      //activate ETH
      digitalWrite(4, HIGH);  //turn off SD
      digitalWrite(10, LOW);
    }
  }

  void start_SD_Log(void) {
    //activate SD
    digitalWrite(10, HIGH);  //turn off ETH
    digitalWrite(4, LOW);

    if (SDfailed == 1) {
      init_SD(1);
    }
    if (SDfailed == 0) {
      logfile = SD.open(SDfileName, FILE_WRITE);
      
      if (logfile) {
        SDfailed = 0;
        if (logfile.size() >= MAX_LOG_SIZE) {
          //next time new file -> set filename
          set_next_log_filename(SDfileName);
          #ifdef STORE_LOG_NR_EEPROM
            write_EEPROM(52, SDfileName[4]);
            write_EEPROM(53, SDfileName[5]);
          #endif
          //delete the new file, if it exist
          SD.remove(SDfileName);
          Serial.print(F("New logfile will be created: "));
          Serial.println(SDfileName);
        }
      }
      else {
        Serial.println(F("Can't write to SD card! No log will be stored!"));
        //try next time to reinit the SD card
        SDfailed = 1;
      }
    }
  }

  void end_SD_Log(void) {
    if (logfile) {
      logfile.close();
    }
    //activate ETH
    digitalWrite(4, HIGH);  //turn off SD
    digitalWrite(10, LOW);  
  }

  void set_next_log_filename(char *FileVar) {
    int fileNr = (FileVar[5] - '0');
    if (fileNr == 9) {
      fileNr = (FileVar[4] - '0');
      if (fileNr == 9) {
        //99 files reached, start with 00
        FileVar[4] = '0';
      }
      else {
        fileNr = fileNr + 49;
        FileVar[4] = char(fileNr);
      }
      FileVar[5] = '0';
    }
    else {
      fileNr = fileNr + 49;
      FileVar[5] = char(fileNr);
    }
  }
#endif

    

//変更可能パラメータ
#define G_Param 0
#define R_Param 8191 //二回転分

#define TX_EN 3
#define RX_EN 2

#define WRITE 0x03
#define READ 0x02

#define MAX_PACKET_SIZE 64  // 最大受信サイズを定義

uint8_t CRC_L;
uint8_t CRC_H;

uint8_t headPkt[] = { 0xFF, 0xFF, 0xFD, 0x00 };
uint8_t idPkt[1] = {};
uint8_t lengthPkt[2] = {};
uint8_t comPkt[1] = {};
uint8_t addPkt[2] = {};
uint8_t CRCPkt[] = { CRC_L, CRC_H };

unsigned short update_crc(unsigned short crc_accum, unsigned char* data_blk_ptr, unsigned short data_blk_size);

uint8_t rxBuffer[MAX_PACKET_SIZE];  // データの入れ物
int rxIndex = 0;                    // 現在の書き込み位置
void processPacket(uint8_t* data, int length);

void TX_data(uint8_t id, uint8_t command, uint8_t add, uint8_t dataSize, uint8_t* data);  //下記コマンド入力専用のデータ送信コマンド

void setup() {
  // パソコンとの通信用（シリアルモニター）
  Serial.begin(9600);

  // TXD1(Serial1)の初期化
  // ボードによってピン番号は異なりますが、通常はTX1ピンから出力されます
  Serial1.begin(57600);
  pinMode(RX_EN, OUTPUT);
  pinMode(TX_EN, OUTPUT);
  digitalWrite(TX_EN, LOW);
  digitalWrite(RX_EN, HIGH);

  Serial.println("Ready. Please type 'START' to send data.");
}

void loop() {
  while (Serial.available() > 0) {
    uint8_t incomingByte = Serial.read();

    if (incomingByte == '\n') {  // 次の受信のためにインデックスをリセット
      processPacket(rxBuffer, rxIndex);
      if (rxBuffer[0] == 'G') {

        uint8_t Pram[4] = { 0x01, 0x00, 0x00, 0x00 };
        TX_data(1, 3, 64, 2, Pram);  //トルクイネーブル
        delay(3);
        TX_data(2, 3, 64, 2, Pram);  //トルクイネーブル
        delay(3);
        Pram[0] = G_Param & 0x00FF;
        Pram[1] = (G_Param >> 8) & 0x00FF;
        Pram[2] = (G_Param >> 16) & 0x00FF;
        Pram[3] = (G_Param >> 24) & 0x00FF;
        TX_data(1, 3, 116, 4, Pram);
        delay(3);
        TX_data(2, 3, 116, 4, Pram);

      } else if (rxBuffer[0] == 'R') {

        uint8_t Pram[4] = { 0x01, 0x00, 0x00, 0x00 };
        TX_data(1, 3, 64, 2, Pram);  //トルクイネーブル
        delay(3);
        TX_data(2, 3, 64, 2, Pram);  //トルクイネーブル
        delay(3);
        Pram[0] = R_Param & 0x00FF;
        Pram[1] = (R_Param >> 8) & 0x00FF;
        Pram[2] = (R_Param >> 16) & 0x00FF;
        Pram[3] = (R_Param >> 24) & 0x00FF;
        TX_data(1, 3, 116, 4, Pram);
        delay(3);
        TX_data(2, 3, 116, 4, Pram);

      } else if (rxBuffer[0] == 'S') {
        uint8_t Pram[4] = { 0x01, 0x00, 0x00, 0x00 };
        TX_data(2, 3, 116, 4, Pram);  //手動打ち込みしたコマンド送付
      } else {
        Serial.println("error");
      }

      rxIndex = 0;
      
    } else {
      // バッファオーバーフロー防止
      if (rxIndex < MAX_PACKET_SIZE - 1) {
        rxBuffer[rxIndex] = incomingByte;
        rxIndex++;
      } else {
        // バッファがいっぱいになった場合の処理（必要に応じて）
        Serial.println("Error: Buffer Overflow");
        rxIndex = 0;
      }
    }

  }

  if (Serial1.available() > 0) {
    byte r_Data = Serial1.read();
    // シリアルモニターに見やすく表示
    /*
    Serial.print("Received from RXD1: 0x");
    if (r_Data < 16) Serial.print("0");  // 1桁の場合に0を補完 (0x0Fなど)
    Serial.println(r_Data, HEX);
    */
  }
  //ここまで
}

void processPacket(uint8_t* data, int length) {
  Serial.print("Packet Received (Length: ");
  Serial.print(length);
  Serial.print("): ");

  for (int i = 0; i < length; i++) {
    if (data[i] < 0x10) Serial.print("0");
    Serial.print(data[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
}

void TX_data(uint8_t id, uint8_t command, uint8_t add, uint8_t dataSize, uint8_t* data) {
  //データの送付（まずSerial.print()）
  idPkt[0] = id;
  comPkt[0] = command;
  addPkt[1] = (add >> 8) & 0xFF;
  addPkt[0] = add & 0xFF;
  uint8_t txPktSize;

  if (command == READ) {
    txPktSize = 2;
  } else if (command == WRITE) {
    txPktSize = dataSize;
  }

  uint8_t txPkt[txPktSize];

  if (command == READ) {
    txPkt[0] = dataSize;
    txPkt[1] = 0x00;
  } else if (command == WRITE) {
    for (int i = 0; i < dataSize; i++) {
      txPkt[i] = data[i];
    }
  }

  const size_t pktSize = sizeof(headPkt) + sizeof(idPkt) + sizeof(lengthPkt) + sizeof(comPkt) + sizeof(addPkt) + sizeof(txPkt) + sizeof(CRCPkt);
  uint8_t transPkt[pktSize];

  lengthPkt[1] = ((pktSize - 7) >> 8) & 0xFF;  //*-7:ヘッド4Byte、ID1byte、パケット長2Byte、
  lengthPkt[0] = (pktSize - 7) & 0xFF;

  size_t currentIndex = 0;
  memcpy(transPkt + currentIndex, headPkt, sizeof(headPkt));
  currentIndex += sizeof(headPkt);
  memcpy(transPkt + currentIndex, idPkt, sizeof(idPkt));
  currentIndex += sizeof(idPkt);
  memcpy(transPkt + currentIndex, lengthPkt, sizeof(lengthPkt));
  currentIndex += sizeof(lengthPkt);
  memcpy(transPkt + currentIndex, comPkt, sizeof(comPkt));
  currentIndex += sizeof(comPkt);
  memcpy(transPkt + currentIndex, addPkt, sizeof(addPkt));
  currentIndex += sizeof(addPkt);
  memcpy(transPkt + currentIndex, txPkt, sizeof(txPkt));
  currentIndex += sizeof(txPkt);
  memcpy(transPkt + currentIndex, CRCPkt, sizeof(CRCPkt));
  currentIndex += sizeof(CRCPkt);

  unsigned short CRC = update_crc(0, transPkt, pktSize - 7 + 5);  //*-7:ヘッド4Byte、ID1byte、パケット長2Byte、+5:指定値
  transPkt[pktSize - 1] = ((CRC >> 8) & 0x00FF);                  //CRC_Lの代入
  transPkt[pktSize - 2] = (CRC & 0x00FF);                         //CRC_Hの代入

  //シリアルモニタで見たいときはONにしよう
  /*
  for (int i = 0; i < sizeof(transPkt); i++) {
    Serial.print("Transrate from TXD1: 0x");
    if (transPkt[i] < 16) Serial.print("0");  // 1桁の場合に0を補完 (0x0Fなど)
    Serial.println(transPkt[i], HEX);
  }
*/

  digitalWrite(TX_EN, HIGH);
  digitalWrite(RX_EN, LOW);

  Serial1.write(transPkt, sizeof(transPkt));
/*
  //直接コマンド打ち込みと調節をしたいならこれを有効にして、上のSerial1.writeはしっかりと削除すること
  uint8_t testPkt[] = { 0xFF, 0xFF, 0xFD, 0x00, 0x01, 0x06, 0x00, 0x03, 0x0B, 0x00, 0x05, 0x00, 0x00 };
  CRC = update_crc(0, testPkt, sizeof(testPkt) - 7 + 5);  //*-7:ヘッド4Byte、ID1byte、パケット長2Byte、+5:指定値
  testPkt[sizeof(testPkt) - 1] = ((CRC >> 8) & 0x00FF);   //CRC_Hの代入
  testPkt[sizeof(testPkt) - 2] = (CRC & 0x00FF);          //CRC_Lの代入
  for (int i = 0; i < sizeof(testPkt); i++) {
    Serial.print("Transrate from TXD1: 0x");
    if (testPkt[i] < 16) Serial.print("0");  // 1桁の場合に0を補完 (0x0Fなど)
    Serial.println(testPkt[i], HEX);
  }
  Serial1.write(testPkt, sizeof(testPkt));
  //ここまで
*/
  Serial1.flush();

  digitalWrite(TX_EN, LOW);
  digitalWrite(RX_EN, HIGH);
};

unsigned short update_crc(unsigned short crc_accum, unsigned char* data_blk_ptr, unsigned short data_blk_size) {
  unsigned short i, j;
  unsigned short crc_table[256] = {
    0x0000, 0x8005, 0x800F, 0x000A, 0x801B, 0x001E, 0x0014, 0x8011,
    0x8033, 0x0036, 0x003C, 0x8039, 0x0028, 0x802D, 0x8027, 0x0022,
    0x8063, 0x0066, 0x006C, 0x8069, 0x0078, 0x807D, 0x8077, 0x0072,
    0x0050, 0x8055, 0x805F, 0x005A, 0x804B, 0x004E, 0x0044, 0x8041,
    0x80C3, 0x00C6, 0x00CC, 0x80C9, 0x00D8, 0x80DD, 0x80D7, 0x00D2,
    0x00F0, 0x80F5, 0x80FF, 0x00FA, 0x80EB, 0x00EE, 0x00E4, 0x80E1,
    0x00A0, 0x80A5, 0x80AF, 0x00AA, 0x80BB, 0x00BE, 0x00B4, 0x80B1,
    0x8093, 0x0096, 0x009C, 0x8099, 0x0088, 0x808D, 0x8087, 0x0082,
    0x8183, 0x0186, 0x018C, 0x8189, 0x0198, 0x819D, 0x8197, 0x0192,
    0x01B0, 0x81B5, 0x81BF, 0x01BA, 0x81AB, 0x01AE, 0x01A4, 0x81A1,
    0x01E0, 0x81E5, 0x81EF, 0x01EA, 0x81FB, 0x01FE, 0x01F4, 0x81F1,
    0x81D3, 0x01D6, 0x01DC, 0x81D9, 0x01C8, 0x81CD, 0x81C7, 0x01C2,
    0x0140, 0x8145, 0x814F, 0x014A, 0x815B, 0x015E, 0x0154, 0x8151,
    0x8173, 0x0176, 0x017C, 0x8179, 0x0168, 0x816D, 0x8167, 0x0162,
    0x8123, 0x0126, 0x012C, 0x8129, 0x0138, 0x813D, 0x8137, 0x0132,
    0x0110, 0x8115, 0x811F, 0x011A, 0x810B, 0x010E, 0x0104, 0x8101,
    0x8303, 0x0306, 0x030C, 0x8309, 0x0318, 0x831D, 0x8317, 0x0312,
    0x0330, 0x8335, 0x833F, 0x033A, 0x832B, 0x032E, 0x0324, 0x8321,
    0x0360, 0x8365, 0x836F, 0x036A, 0x837B, 0x037E, 0x0374, 0x8371,
    0x8353, 0x0356, 0x035C, 0x8359, 0x0348, 0x834D, 0x8347, 0x0342,
    0x03C0, 0x83C5, 0x83CF, 0x03CA, 0x83DB, 0x03DE, 0x03D4, 0x83D1,
    0x83F3, 0x03F6, 0x03FC, 0x83F9, 0x03E8, 0x83ED, 0x83E7, 0x03E2,
    0x83A3, 0x03A6, 0x03AC, 0x83A9, 0x03B8, 0x83BD, 0x83B7, 0x03B2,
    0x0390, 0x8395, 0x839F, 0x039A, 0x838B, 0x038E, 0x0384, 0x8381,
    0x0280, 0x8285, 0x828F, 0x028A, 0x829B, 0x029E, 0x0294, 0x8291,
    0x82B3, 0x02B6, 0x02BC, 0x82B9, 0x02A8, 0x82AD, 0x82A7, 0x02A2,
    0x82E3, 0x02E6, 0x02EC, 0x82E9, 0x02F8, 0x82FD, 0x82F7, 0x02F2,
    0x02D0, 0x82D5, 0x82DF, 0x02DA, 0x82CB, 0x02CE, 0x02C4, 0x82C1,
    0x8243, 0x0246, 0x024C, 0x8249, 0x0258, 0x825D, 0x8257, 0x0252,
    0x0270, 0x8275, 0x827F, 0x027A, 0x826B, 0x026E, 0x0264, 0x8261,
    0x0220, 0x8225, 0x822F, 0x022A, 0x823B, 0x023E, 0x0234, 0x8231,
    0x8213, 0x0216, 0x021C, 0x8219, 0x0208, 0x820D, 0x8207, 0x0202
  };

  for (j = 0; j < data_blk_size; j++) {
    i = ((unsigned short)(crc_accum >> 8) ^ data_blk_ptr[j]) & 0xFF;
    crc_accum = (crc_accum << 8) ^ crc_table[i];
  }

  return crc_accum;
}
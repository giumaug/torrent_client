#include "TrackerProtocol.hpp"
#include <cstring>
#include <unistd.h>

//https://www.geeksforgeeks.org/cpp/udp-server-client-implementation-c/
//https://gist.github.com/stefan-wolfsheimer/502bfa67a4e598ca97f04733f86aa4c1
//https://linuxgazette.net/issue74/tougher.html

TrackerProtocol::TrackerProtocol(std::string _ip, unsigned short _port) : ip{_ip}, port{_port}  {
  if ((sockfd = ::socket(AF_INET, SOCK_DGRAM, 0)) < 0 ) 
    throw TrackerProtocolException (SOCKET_CREATION_FAILED);
    
  servaddr = new sockaddr_in; 
  std::memset(servaddr, 0, sizeof(servaddr)); 
  servaddr.sin_family    = AF_INET; // IPv4 
  servaddr.sin_addr.s_addr = inet_addr(ip.c_str()); 
  servaddr.sin_port = htons(port); 

   if(::connect(sockfd,(struct sockaddr *)servaddr, sizeof(sockaddr_in)) < 0)
     throw TrackerProtocolException (SOCKET_CREATION_FAILED);  
}

TrackerProtocol::~TrackerProtocol() {
  close(sockfd);
  delete servaddr;
}

ConnectResponse TrackerProtocol::connect(ConnectRequest cRequest) {
  unsigned char requestPayload[16];
  unsigned char responsePayload[16];
  unsigned int _transId;
  unsigned int rcvTransId;
  unsigned int action;
  unsigned long connId;
  unsigned short retryNum;
  unsigned int payloadSize;
  struct timeval timeout;
  ConnectResponse cResponse;
  
  _transId = cRequest.transactionId[0] << 24 + cRequest.transactionId[1] << 16 + cRequest.transactionId[2] << 8 + cRequest.transactionId[3];
  
  //protocol_id
  requestPayload[0] = 0x0;
  requestPayload[1] = 0x0;
  requestPayload[2] = 0x04;
  requestPayload[3] = 0x17;
  requestPayload[4] = 0x27;
  requestPayload[5] = 0x10;
  requestPayload[6] = 0x19;
  requestPayload[7] = 0x80;
   
  //action
  requestPayload[8] = 0x0;
  requestPayload[9] = 0x0;
  requestPayload[10] = 0x0;
  requestPayload[11] = 0x0;
   
  //transaction_id
  requestPayload[12] = cRequest.transactionId[0];
  requestPayload[13] = cRequest.transactionId[1];
  requestPayload[14] = cRequest.transactionId[2];
  requestPayload[15] = cRequest.transactionId[3];
  
  ::write(sockfd, requestPayload, 16);
  retryNum = 0;
  while (retryNum < 8) {
    timeout.tv_sec = 15 * 2 ^ retryNum;
    timeout.tv_usec = 0;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(struct timeval));
    payloadSize = ::read(sockfd, responsePayload, 16);
    if (payloadSize < 0) {
		if (errno != EWOULDBLOCK) {
			throw TrackerProtocolException (READ_ERROR);
		}
		retryNum++;
		continue;
	}
    if (payloadSize != 16) throw TrackerProtocolException (WRONG_PAYLOAD);
    action = responsePayload[0] << 24 + responsePayload[1] << 16 + responsePayload[2] << 8 + responsePayload[3];	  
    rcvTransId = responsePayload[4] << 24 + responsePayload[5] << 16 + responsePayload[6] << 8 + responsePayload[7];
    if(action != 0 || _transId != rcvTransId)
      throw TrackerProtocolException (WRONG_PAYLOAD);
      
    cResponse.connectionId[0] = responsePayload[15];
    cResponse.connectionId[1] = responsePayload[14];
    cResponse.connectionId[2] = responsePayload[13];
    cResponse.connectionId[3] = responsePayload[12];
    cResponse.connectionId[4] = responsePayload[11];
    cResponse.connectionId[5] = responsePayload[10];
    cResponse.connectionId[6] = responsePayload[9];
    cResponse.connectionId[7] = responsePayload[8];
    break;
  }  
  return cResponse;
}

AnnounceResponse TrackerProtocol::announce(AnnounceRequest aRequest) {
  struct AnnounceResponse aResponse;
  unsigned int transId;
  unsigned int rcvTransId;
  unsigned short retryNum;
  unsigned char requestPayload[98];
  unsigned char responsePayload[16];
  unsigned int payloadSize;
  struct timeval timeout;
  unsigned short peerNum;
  
  //connectionId
  requestPayload[0] = aRequest.connectionId[0];
  requestPayload[1] = aRequest.connectionId[1];
  requestPayload[2] = aRequest.connectionId[2];
  requestPayload[3] = aRequest.connectionId[3];
  requestPayload[4] = aRequest.connectionId[4];
  requestPayload[5] = aRequest.connectionId[5];
  requestPayload[6] = aRequest.connectionId[6];
  requestPayload[7] = aRequest.connectionId[7];
  
  //action
  requestPayload[8] = 0;
  requestPayload[9] = 0;
  requestPayload[10] = 0;
  requestPayload[11] = 1;
  
  //transactionId
  requestPayload[12] = aRequest.transactionId[0];
  requestPayload[13] = aRequest.transactionId[1];
  requestPayload[14] = aRequest.transactionId[2];
  requestPayload[15] = aRequest.transactionId[3];
  
  //infoHash
  requestPayload[16] = aRequest.infoHash[0];
  requestPayload[17] = aRequest.infoHash[1];
  requestPayload[18] = aRequest.infoHash[2];
  requestPayload[19] = aRequest.infoHash[3];
  requestPayload[20] = aRequest.infoHash[4];
  requestPayload[21] = aRequest.infoHash[5];
  requestPayload[22] = aRequest.infoHash[6];
  requestPayload[23] = aRequest.infoHash[7];
  requestPayload[24] = aRequest.infoHash[8];
  requestPayload[25] = aRequest.infoHash[9];
  requestPayload[26] = aRequest.infoHash[10];
  requestPayload[27] = aRequest.infoHash[11];
  requestPayload[28] = aRequest.infoHash[12];
  requestPayload[29] = aRequest.infoHash[13];
  requestPayload[30] = aRequest.infoHash[14];
  requestPayload[31] = aRequest.infoHash[15];
  requestPayload[32] = aRequest.infoHash[16];
  requestPayload[33] = aRequest.infoHash[17];
  requestPayload[34] = aRequest.infoHash[18];
  requestPayload[35] = aRequest.infoHash[19];
  
  //peerId
  requestPayload[36] = aRequest.peerId[0];
  requestPayload[37] = aRequest.peerId[1];
  requestPayload[38] = aRequest.peerId[2];
  requestPayload[39] = aRequest.peerId[3];
  requestPayload[40] = aRequest.peerId[4];
  requestPayload[41] = aRequest.peerId[5];
  requestPayload[42] = aRequest.peerId[6];
  requestPayload[43] = aRequest.peerId[7];
  requestPayload[44] = aRequest.peerId[8];
  requestPayload[45] = aRequest.peerId[9];
  requestPayload[46] = aRequest.peerId[10];
  requestPayload[47] = aRequest.peerId[11];
  requestPayload[48] = aRequest.peerId[12];
  requestPayload[49] = aRequest.peerId[13];
  requestPayload[50] = aRequest.peerId[14];
  requestPayload[51] = aRequest.peerId[15];
  requestPayload[52] = aRequest.peerId[16];
  requestPayload[53] = aRequest.peerId[17];
  requestPayload[54] = aRequest.peerId[18];
  requestPayload[55] = aRequest.peerId[19];
  
  //downloaded
  requestPayload[56] = aRequest.downloaded[0];
  requestPayload[57] = aRequest.downloaded[1];
  requestPayload[58] = aRequest.downloaded[2];
  requestPayload[59] = aRequest.downloaded[3];
  requestPayload[60] = aRequest.downloaded[4];
  requestPayload[61] = aRequest.downloaded[5];
  requestPayload[62] = aRequest.downloaded[6];
  requestPayload[63] = aRequest.downloaded[7];
  
  //left
  requestPayload[64] = aRequest.left[0];
  requestPayload[65] = aRequest.left[1];
  requestPayload[66] = aRequest.left[2];
  requestPayload[67] = aRequest.left[3];
  requestPayload[68] = aRequest.left[4];
  requestPayload[69] = aRequest.left[5];
  requestPayload[70] = aRequest.left[6];
  requestPayload[71] = aRequest.left[7];
  
  //uploaded
  requestPayload[72] = aRequest.uploaded[0];
  requestPayload[73] = aRequest.uploaded[1];
  requestPayload[74] = aRequest.uploaded[2];
  requestPayload[75] = aRequest.uploaded[3];
  requestPayload[76] = aRequest.uploaded[4];
  requestPayload[77] = aRequest.uploaded[5];
  requestPayload[78] = aRequest.uploaded[6];
  requestPayload[79] = aRequest.uploaded[7];
  
  //event
  requestPayload[80] = 0;
  requestPayload[81] = 0;
  requestPayload[82] = 0;
  requestPayload[83] = 0;
  
  //ip
  requestPayload[84] = aRequest.ip[0];
  requestPayload[85] = aRequest.ip[1];
  requestPayload[86] = aRequest.ip[2];
  requestPayload[87] = aRequest.ip[3];
  
  //key
  requestPayload[88] = aRequest.key[0];
  requestPayload[89] = aRequest.key[1];
  requestPayload[90] = aRequest.key[2];
  requestPayload[91] = aRequest.key[3];
  
  //numWant
  requestPayload[92] = 0xff;
  requestPayload[93] = 0xff;
  requestPayload[94] = 0xff;
  requestPayload[95] = 0xff;
  
  //port
  requestPayload[96] = aRequest.port[0];
  requestPayload[97] = aRequest.port[1];
  
  ::write(sockfd, requestPayload, 16);
  
  retryNum = 0;
  while (retryNum < 8) {
    timeout.tv_sec = 15 * 2 ^ retryNum;
    timeout.tv_usec = 0;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(struct timeval));
    payloadSize = ::read(sockfd, responsePayload, 16);
    if (payloadSize < 0) {
		if (errno != EWOULDBLOCK) {
			throw TrackerProtocolException (READ_ERROR);
		}
		retryNum++;
		continue;
	}
	if (payloadSize < 20) throw TrackerProtocolException (WRONG_PAYLOAD);
	
	transId = aRequest.transactionId[3] << 24 + aRequest.transactionId[2] << 16 + aRequest.transactionId[1] << 8 + aRequest.transactionId[0];
	rcvTransId = responsePayload[7] << 24 + responsePayload[6] << 16 + responsePayload[5] << 8 + responsePayload[4];
	
	if(transId != rcvTransId || ((payloadSize - 20) % 6) != 0)
      throw TrackerProtocolException (WRONG_PAYLOAD);
    
    aResponse.interval[0] = responsePayload[8];
    aResponse.interval[1] = responsePayload[9];
    aResponse.interval[2] = responsePayload[10];
    aResponse.interval[3] = responsePayload[11];
    
    aResponse.leechers[0] = responsePayload[12];
    aResponse.leechers[1] = responsePayload[13];
    aResponse.leechers[2] = responsePayload[14];
    aResponse.leechers[3] = responsePayload[15];
    
    aResponse.seeders[0] = responsePayload[16];
    aResponse.seeders[1] = responsePayload[17];
    aResponse.seeders[2] = responsePayload[18];
    aResponse.seeders[3] = responsePayload[19];
    
    peerNum = (payloadSize - 20) / 6;
    std::vector<Peer> peers;
    for (int i = 0; i < peerNum; i++) {
      Peer peer;
      peer.ip[0] = responsePayload[20 + 6 * i];
	  peer.ip[1] = responsePayload[21 + 6 * i];
      peer.ip[2] = responsePayload[22 + 6 * i];
      peer.ip[3] = responsePayload[23 + 6 * i];
      peer.port[0] = responsePayload[24 + 6 * i];
      peer.port[1] = responsePayload[25 + 6 * i];
      aResponse.peers.push_back(peer);
    }
    break;
  }
  return aResponse;
}

#pragma once

#include <string>
#include <vector>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

constexpr auto socket_creation_failed = "Socket creation failed.";
constexpr auto wrong_payload = "Wrong payload.";
constexpr auto generic_error = "Generic error.";

enum EX_CODE
{
	SOCKET_CREATION_FAILED,
	WRONG_PAYLOAD,
	READ_ERROR,
	GENERIC_ERROR,
	CONNECT_FAILED
};

class TrackerProtocolException {
  public:
    TrackerProtocolException (EX_CODE _ex) : ex(_ex) {};
    ~TrackerProtocolException (){};
    std::string description() {
	  std::string errorDesc;	 
        switch(ex) {
          case SOCKET_CREATION_FAILED:
            errorDesc = socket_creation_failed;
            break;
          case WRONG_PAYLOAD:
            errorDesc = wrong_payload;
            break;
          default:
            errorDesc = generic_error;
        }
        return errorDesc;
    }
  private:
    EX_CODE ex;
};

enum Status {
  SUCCESS,
  ERROR
};

struct ConnectRequest {
  unsigned char transactionId[4];
};

struct ConnectResponse {
  unsigned char connectionId[8];
};

struct AnnounceRequest {
  unsigned char connectionId[8];
  unsigned char transactionId[4];
  unsigned char infoHash[20];
  unsigned char peerId[20];
  unsigned char ip[4];
  unsigned char port[2];
  unsigned char uploaded[8];
  unsigned char downloaded[8];
  unsigned char left[8];
  unsigned char key[4];
  
};

struct Peer {
  
  unsigned char ip[4];
  unsigned char port[2];
};

struct AnnounceResponse {
  unsigned char seeders[32];
  unsigned char leechers[32];
  unsigned char interval[32];
  std::vector<Peer> peers; 
};

class TrackerProtocol {
  private:             
    const unsigned int ip;        
    const unsigned short port;
    int sockfd;
    struct sockaddr_in* servaddr; 
  public:
    TrackerProtocol(std::string _ip, unsigned short _port);
    ~TrackerProtocol();
    ConnectResponse connect(ConnectRequest cRequest);
    AnnounceResponse announce(AnnounceRequest aRequest);
};

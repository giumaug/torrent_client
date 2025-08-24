#include <string>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>
#include <random>
#include <openssl/sha.h>
#include "bencoding/bencode.hpp"
#include "bencoding/bencoding.h"
#include "Common.hpp"
#include "Message.hpp"
#include "Torrent.hpp"

void printPeers(std::vector<Peer> peers) {
  std::cout << "Tcp peers address." << std::endl;	
  for (auto it = peers.begin(); it != peers.end(); ++it) {
	  std::cout << it->ip << ":" << it->port << std::endl;
  }
}

void printSha1(std::string val) {
  for (int i = 0; i < 20; i++) {
	unsigned int hashVal = (unsigned char) val.at(i);
    std::cout << std::setfill('0') << std::setw(2) << std::hex << hashVal;
  }
  std::cout << std::dec << std::endl;
}

std::string doSha1(std::string src) {
  std::string dest = "XXXXXXXXXXXXXXXXXXXX";
  
  SHA1(reinterpret_cast<const unsigned char*>(src.c_str()), 
    src.length(), 
    reinterpret_cast<unsigned char*>(const_cast<char*>(dest.c_str())));
  printSha1(dest);
  return dest;
}
	
std::string randomSequence(unsigned short size, unsigned short start, unsigned short end) {
	std::string val = "";
	std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distr(start, end); 
	
	for (int i = 0; i < size; i++) {
	  val += distr(gen) ;
	}
	return val;
}

void Torrent::Announce(std::string torrentURL, std::string ip, std::string port) {
  std::string trackerURL;
  
  std::ifstream in(torrentURL);
  auto decodedTorrent = bencode::decode(in, bencode::no_check_eof);
  auto keys = std::get<bencode::dict>(decodedTorrent);
  try {
    for (auto it = keys.begin(); it != keys.end(); ++it) {
	  if (it->first == "announce") {
        trackerURL = std::get<bencode::string>( decodedTorrent["announce"]);
        break;
	  }
	  if (it->first == "announce-list") {
		  //manage announce-list
	  }	
	}  
  } catch (std::bad_variant_access& ex) {
     std::cout << "Exception bad variant access." << std::endl;
  }
  	  
  auto info = decodedTorrent["info"];
  auto encodedInfo = bencode::encode(info);
  auto left = std::to_string(std::get<bencode::integer>(info["length"]));
  this.pieceLength = std::to_string(std::get<bencode::integer>(info["piece length"]));
  //auto peerId = randomSequence(20, 33, 126);
  this.infoHash = doSha1(encodedInfo);
  this.piecesNum = left / this.pieceLength;
  piecesStatus.resize(this.piecesNum);
  for (auto i = 0; i < this.piecesNum; i++) piecesStatus[i] = NOT_DOWNLOADED;
  
  cpr::Response r = cpr::Get(cpr::Url{trackerURL},
    cpr::Parameters{{"info_hash", infoHash},
	  {"peer_id", this.peerId},
	  {"ip", ip},
	  {"port", port},
	  {"uploaded", "0"},
	  {"downloaded", "0"},
	  {"left", left},
	  {"event", "0"}});
	 
   std::cout << r.text << std::endl;	  
   std::vector<Peer> decodedPeers; 
   auto announceResponse = bencode::decode(r.text);
   
   auto peers = std::get<bencode::list>(announceResponse["peers"]);
   for (auto peerIt = peers.begin(); peerIt != peers.end(); ++peerIt) {
     Peer peer;	   
	 auto peerData = std::get<bencode::dict>(*peerIt); 
	 peer.ip = std::get<bencode::string>(peerData["ip"]);
	 peer.port = (unsigned short) std::get<bencode::integer>(peerData["port"]);
	 this.peers.push_back(peer);   
   }
   printPeers(decodedPeers);
}

Torrent::Torren() {
  this.peerId = randomSequence(20, 33, 126); 	
}

void Torrent::upload() {
	
}

void Torrent::download() {

}

void downloadFromPeer(Peer peer) {
  unsigned int blockCount = pieceLength / this.blockSize;
  PeerSession peerSession;
  
  peerSession.open(peer.ip, peer.port);
  if (peerSession.handshake(this.infoHash, this.peerId)) throw TorrentException (HANDSHAKE_ERROR);
  Message bitField = peerSession.receive();
  if (bitField.id != BITFIELD) throw TorrentException (READ_ERROR);
  Message interested;
  interested.id = INTERESTED;
  interested.length = 5;
  peerSession.send(interested);
  Message unchoke = peerSession.receive();
  if (unchoke.id != UNCHOKE) throw TorrentException (READ_ERROR);
  
  int pieceIndex = rand() % piecesNum;
  int pieceByte = pieceIndex / 8;
  int pieceBit = pieceIndex % 8;
  bool piecePresent = bitField.payload[pieceByte] & pieceBit;
  
  pStatusMtx.try_lock());
  bool downloadPiece = false;
  bool pieceNotDownloaded = piecesStatus[pieceIndex] == NOT_DOWNLOADED;
  if (piecePresent & pieceNotDownloaded) {
    downloadPiece = true;
	piecesStatus[pieceIndex] = DOWNLOADING;
  }
  pStatusMtx.unlock();
  if (downloadPiece) {
    bool isLastPiece = piecesNum == pieceIndex;
    if (piecesNum == pieceIndex && (pieceLength % this.blockSize) > 0) {
		//request last block!!!
    }
    
    
    
    for (int i = 0; i < blockCount; i++) {
	  Message request;
	  request.id = REQUEST;
	  request.length = 13;
	  request.payload = Message::requestPayload(pieceIndex, (i * this.blockSize), this.blockSize);
	  peerSession.send(request);
	  
	  
	  	
    }	  
  }
  
  
  
  
  //   while(1) 
//    1: send request pece
//    2:switch(read) 
//      if peace goto 1
//      if have update bitfield
//      if choke goto 2 
  
	
}



void ___downloadFromPeer(Peer peer) {
  int sockfd;
  struct sockaddr_in* servaddr;
  std::string bitFieldMsg;
  
  if ((sockfd = ::socket(AF_INET, SOCK_DGRAM, 0)) < 0 ) 
    throw TorrentException (SOCKET_CREATION_FAILED);
    
  servaddr = new sockaddr_in; 
  std::memset(servaddr, 0, sizeof(servaddr)); 
  servaddr.sin_family    = AF_INET; // IPv4 
  servaddr.sin_addr.s_addr = inet_addr(peer.ip); 
  servaddr.sin_port = htons(perr.port); 

   if(::connect(sockfd, (struct sockaddr *)servaddr, sizeof(sockaddr_in)) < 0)
     throw TrackerProtocolException (CONNECT_FAILED);
     
  //payload[0] = 0x13;
  //strncpy(&payload[1], "BitTorrent protocol", 19);
  //strncpy(&payload[20], "\0\0\0\0\0\0\0\0", 8);
  //strncpy(&payload[28], this.infoHash.c_str(), 20);
  //strncpy(&payload[48], this.peerId.c_str(), 20);
  std::string rHandshake = "";
  rHandshake.resize(68);
  std::string wHandshake = "\x13" + "BitTorrent protocol" + "\x0\x0\x0\x0\x0\x0\x0\x0" + this.infoHash +  this.peerId;
  
  if(::send(sockfd, &Handshake[0], (size_t) wPayload.length(), 0) < 0)
    throw TrackerProtocolException (WRITE_ERROR);
     
  if(::recv(sockfd, &Handshake[0], (size_t) rPayload.length(), MSG_WAITALL) < 0)
    throw TrackerProtocolException (READ_ERROR); 
    
  if (rHandshake != wHandshake)  throw TrackerProtocolException (HANDSHAKE_ERROR);
  
  bitFieldMsgSize = 1 + 4 + (piecesNum / 8) + ((piecesNum % 8) != 0 ? 1 : 0);
  std::string bitFieldMsg = "";
  bitFieldMsg.resize(bitFieldMsgSize);
  
  if(::recv(sockfd, &bitField[0], (size_t) bitFieldMsgSize, MSG_WAITALL) < 0)
    throw TrackerProtocolException (READ_ERROR);
  if (bitField[0] != 5) throw TrackerProtocolException (READ_ERROR);
  
  std::string interestedMsg = "\0\0\0\5\2";
  if(::send(sockfd, &interestedMsg[0], (size_t) interestedMsg.length(), 0) < 0)
    throw TrackerProtocolException (WRITE_ERROR);
    
  std::string unchockeMsg = "";  "\0\0\0\5\1";
  if(::recv(sockfd, &unchockeMsg[0], (size_t) unchockeMsg.length(), MSG_WAITALL) < 0)
    throw TrackerProtocolException (READ_ERROR);
  if (unchockeMsg != "\0\0\0\5\1")
    throw TrackerProtocolException (READ_ERROR);
    
//   while(1) 
//    1: send request pece
//    2:switch(read) 
//      if peace goto 1
//      if have update bitfield
//      if choke goto 2 
  
  
  
  
  
    
    
   
  
     
     
     
}





int main() {
  download("/home/peppe/Desktop/vlsi/cpp/torrent_client/doc/torrent_files/debian.torrent",
    "127.0.0.1",
    "6666");
  return 0;
}

//g++ -ggdb -std=c++20 -I./torrent -I/home/peppe/Desktop/cpr/install/include ./main.cpp -o main -L/home/peppe/Desktop/cpr/install/lib -lcpr -lcrypto -lcurl -lssl


#include "Common.hpp"
#include "Message.hpp"

using boost::asio::ip::tcp;

void PeerSession::open(std::string ip, unsigned short port) {
  try {
    boost::asio::io_context io_context;
    boost::asio::ip::tcp::socket socket(io_context);
    this.socket.connect( boost::asio::ip::tcp::endpoint( boost::asio::ip::make_address(ip), htons(port)));  
  } catch (std::exception& e) {
    throw TorrentException (OPEN_SESSION_FAILED);
  }
}

void PeerSession::close() {
  try {
    this.socket.close();	  
  } catch (std::exception& e) {
    throw TorrentException (CLOSE_SESSION_FAILED);
  }	  
}

void PeerSession::send(Message message) {
  try {	
    std::vector<char> buffer(message.length);
    buffer[0] = message.length >> 3;
    buffer[1] = (message.length >> 2) & 0xff;
    buffer[2] = (message.length >> 1) & 0xff;
    buffer[3] = message.length & 0xff;
    buffer[4] = static_cast<int>(message.id);
    if (message.length > 5) {
      for (int i = 0; i < (message.length - 5); i++) buffer[i + 5] = message.payload[i];
    }
    this.socket.send(boost::asio::buffer(buffer), 0, error); 
  } catch (std::exception& e) {
    throw TorrentException (OPEN_SESSION_FAILED);
  }
}

Message PeerSession::receive() {
  std::vector<char> headerBuffer(5);
  Message message;
  
  try {
    this.socket.receive(boost::asio::buffer(headerBuffer),MSG_WAITALL, error);
    int msgLength = headerBuffer[0] << 3 + headerBuffer[1] << 2 + headerBuffer[2] << 1 + headerBuffer[3];
    Message.length = msgLength;
    Message.id = static_cast<Color>(headerBuffer[2])); 
    if (msgLength > 5) { 
      std::vector<char> payloadBuffer(msgLength - 5);
      this.socket.receive(boost::asio::buffer(payloadBuffer), MSG_WAITALL, error);
      for (i = 0; i < (msgLength - 5); i++) message.payload[i] = payloadBuffer[i];
    }
  } catch (std::exception& e) {
    throw TorrentException (READ_ERROR);
  }
  return message;	
}

bool PeerSession::handshake(std::string infoHash, std::string peerId) {
  try {	
    std::vector<char> rBuffer(68);
    std::string wHandshake = "\x13" + "BitTorrent protocol" + "\x0\x0\x0\x0\x0\x0\x0\x0" + infoHash +  peerId;
    std::vector<char> wBuffer(wHandshake.begin(), wHandshake.end());
    this.socket.send(boost::asio::buffer(wBuffer), 0, error);
    this.socket.receive(boost::asio::buffer(rBuffer), MSG_WAITALL, error);
    return (wBuffer == rBuffer);
  } catch (std::exception& e) {
    throw TorrentException (HANDSHAKE_ERROR);
  }
}

std::vector<char> Message::requestPayload(unsigned int index, unsigned int begin, unsigned int length) {
  std::vector<char> payload;
	
  payload[0] = index >> 3;
  payload[1] = (index >> 2) & 0xff;
  payload[2] = (index >> 1) & 0xff;
  payload[3] = index & 0xff;
  payload[4] = begin >> 3; 
  payload[5] = (begin >> 2) & 0xff;
  payload[6] = (begin >> 1) & 0xff;
  payload[7] = begin & 0xff;
  payload[8] = this.blockSize >> 3;
  payload[9] = (this.blockSize >> 2) & 0xff;
  payload[10] = (this.blockSize >> 1) & 0xff;
  payload[11] = this.blockSize & 0xff;
  return payload;
}

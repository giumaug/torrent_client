#include "Common.hpp"
#include "Message.hpp"

void PeerSession::open(std::string ip, unsigned short port)
{
  try
  {
    this->socket.connect(boost::asio::ip::tcp::endpoint(boost::asio::ip::make_address(ip), port));
  }
  catch (std::exception &e)
  {
    throw TorrentException(OPEN_SESSION_FAILED);
  }
}

void PeerSession::close()
{
  try
  {
    this->socket.close();
  }
  catch (std::exception &e)
  {
    throw TorrentException(CLOSE_SESSION_FAILED);
  }
}

void PeerSession::send(Message message)
{
  try
  {
    std::vector<unsigned char> buffer(message.length + 4);
    buffer[0] = message.length >> 24;
    buffer[1] = (message.length >> 16) & 0xff;
    buffer[2] = (message.length >> 8) & 0xff;
    buffer[3] = message.length & 0xff;
    buffer[4] = static_cast<int>(message.id);
    if (message.length > 5)
    {
      for (int i = 0; i < message.length - 1; i++)
        buffer[i + 5] = message.payload[i];
    }
    this->socket.send(boost::asio::buffer(buffer), 0);
  }
  catch (std::exception &e)
  {
    throw TorrentException(OPEN_SESSION_FAILED);
  }
}

Message PeerSession::receive()
{
  std::vector<unsigned char> headerBuffer(5);
  Message message;

  try
  {
    this->socket.receive(boost::asio::buffer(headerBuffer), MSG_WAITALL);
    int msgLength = (headerBuffer[0] << 24) + (headerBuffer[1] << 16) + (headerBuffer[2] << 8) + headerBuffer[3];
    message.length = msgLength;
    message.id = static_cast<MESSAGE_ID>(headerBuffer[4]);
    if (msgLength > 1)
    {
      std::vector<unsigned char> payloadBuffer(msgLength - 1);
      this->socket.receive(boost::asio::buffer(payloadBuffer), MSG_WAITALL);
      message.payload = std::move(payloadBuffer);
    }
  }
  catch (std::exception &e)
  {
    throw TorrentException(READ_ERROR);
  }
  return message;
}

bool PeerSession::handshake(std::string infoHash, std::string peerId)
{
  try
  {
    std::vector<char> rBuffer(68);
    std::vector<char> wBuffer;
    wBuffer.push_back(char(0x13));
    for (auto v : {'B', 'i', 't', 'T', 'o', 'r', 'r', 'e', 'n', 't', ' ', 'p', 'r', 'o', 't', 'o', 'c', 'o','l'}) wBuffer.push_back(v);
    for (auto v : {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}) wBuffer.push_back(char(v));
    for (auto v : infoHash) wBuffer.push_back(v);
    for (auto v : peerId) wBuffer.push_back(v);
    
    this->socket.send(boost::asio::buffer(wBuffer), 0);
    this->socket.receive(boost::asio::buffer(rBuffer), MSG_WAITALL);
    return (wBuffer == rBuffer);
  }
  catch (std::exception &e)
  {
    e.what();
    throw TorrentException(HANDSHAKE_ERROR);
  }
}

std::vector<unsigned char> Message::makeRequestPayload(unsigned int index, unsigned int begin, unsigned int blockSize)
{
  std::vector<unsigned char> payload(12);

  payload[0] = index >> 24;
  payload[1] = (index >> 16) & 0xff;
  payload[2] = (index >> 8) & 0xff;
  payload[3] = index & 0xff;
  payload[4] = begin >> 24;
  payload[5] = (begin >> 16) & 0xff;
  payload[6] = (begin >> 8) & 0xff;
  payload[7] = begin & 0xff;
  payload[8] = blockSize >> 24;
  payload[9] = (blockSize >> 16) & 0xff;
  payload[10] = (blockSize >> 8) & 0xff;
  payload[11] = blockSize & 0xff;
  return payload;
}

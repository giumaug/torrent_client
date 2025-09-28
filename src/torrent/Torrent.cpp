#include <string>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>
#include <random>
#include <openssl/sha.h>
#include "bencoding/bencode.hpp"
#include "Common.hpp"
#include "Torrent.hpp"
#include <cpr/cpr.h>

void printPeers(std::vector<Peer> peers)
{
  std::cout << "Tcp peers address." << std::endl;
  for (auto it = peers.begin(); it != peers.end(); ++it)
  {
    std::cout << it->ip << ":" << it->port << std::endl;
  }
}

void printSha1(std::string val)
{
  for (int i = 0; i < 20; i++)
  {
    unsigned int hashVal = (unsigned char)val.at(i);
    //std::cout << std::setfill('0') << std::setw(2) << std::hex << hashVal;
  }
  //std::cout << std::dec << std::endl;
}

std::string doSha1(std::string src)
{
  std::string dest = "XXXXXXXXXXXXXXXXXXXX";

  SHA1(reinterpret_cast<const unsigned char *>(src.c_str()),
       src.length(),
       reinterpret_cast<unsigned char *>(const_cast<char *>(dest.c_str())));
  printSha1(dest);
  return dest;
}

std::string randomSequence(unsigned short size, unsigned short start, unsigned short end)
{
  std::string val = "";
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> distr(start, end);

  for (int i = 0; i < size; i++)
    val += distr(gen);
  return val;
}

Peer::Peer(std::string _ip, unsigned short _port, unsigned int pieceLength, unsigned int blocksCount) : ip{_ip}, port{_port}, blocksBuffer(pieceLength, blocksCount)
{
  status = CHOKED;
}

BlocksBuffer::BlocksBuffer(unsigned int pieceLength, unsigned int blocksCount)
{
  data.resize(pieceLength);
  status.resize(blocksCount);
  this->reset();
}

void BlocksBuffer::reset()
 {
   for (auto it = data.begin(); it != data.end(); ++it)
     *it = 0;
   for (auto it = status.begin(); it != status.end(); ++it)
     *it = false;
 }

void Torrent::announce(std::string torrentURL, std::string ip, std::string port)
{
  try
  {
    std::string trackerURL;
    std::ifstream in(torrentURL);
    auto decodedTorrent = bencode::decode(in, bencode::no_check_eof);
    auto keys = std::get<bencode::dict>(decodedTorrent);

    for (auto it = keys.begin(); it != keys.end(); ++it)
    {
      if (it->first == "announce")
      {
        trackerURL = std::get<bencode::string>(decodedTorrent["announce"]);
        break;
      }
      if (it->first == "announce-list")
      {
        // manage announce-list
      }
    }

    auto info = decodedTorrent["info"];
    auto encodedInfo = bencode::encode(info);
    unsigned int length = std::get<bencode::integer>(info["length"]);
    this->pieceLength = std::get<bencode::integer>(info["piece length"]);
    this->infoHash = doSha1(encodedInfo);
    this->piecesNum = length / this->pieceLength;
    piecesStatus.resize(this->piecesNum);
    auto _tmp = std::get<bencode::string>(info["pieces"]);
    std::vector<char> pieceHash(_tmp.begin(), _tmp.end());
    this->piecesHash = pieceHash;
    for (auto i = 0; i < this->piecesNum; i++)
      piecesStatus[i] = static_cast<std::byte>(NOT_DOWNLOADED);

    cpr::Response r = cpr::Get(cpr::Url{trackerURL},
                               cpr::Parameters{{"info_hash", infoHash},
                                               {"peer_id", this->peerId},
                                               {"ip", ip},
                                               {"port", port},
                                               {"uploaded", "0"},
                                               {"downloaded", "0"},
                                               {"left", std::to_string(length)},
                                               {"event", "0"}});

    std::cout << r.text << std::endl;
    auto announceResponse = bencode::decode(r.text);

    auto peers = std::get<bencode::list>(announceResponse["peers"]);
    for (auto peerIt = peers.begin(); peerIt != peers.end(); ++peerIt)
    {
      auto _peerData = std::get<bencode::dict>(*peerIt);
      std::string _ip = std::get<bencode::string>(_peerData["ip"]);
      unsigned int _port = (unsigned short)std::get<bencode::integer>(_peerData["port"]);
      Peer peer(_ip, _port, this->pieceLength, this->pieceLength / this->blockSize);
      this->peers.push_back(peer);
    }
    printPeers(this->peers);
  }
  catch (std::exception &e)
  {
    e.what();
    throw TorrentException(ANNOUNCE_FAILED);
  }
}

Torrent::Torrent(unsigned int const _blockSize, unsigned int const _parallelReqsNum) : blockSize{_blockSize}, parallelReqsNum{_parallelReqsNum}
{
  this->peerId = randomSequence(20, 33, 126);
}

void Torrent::upload()
{
}

void Torrent::download()
{
  Peer peer = this->peers[0];
  downloadFromPeer(peer);
}

bool Torrent::selectPeace(PeerSession &peerSession, Peer &peer)
{
  bool pieceFound = false;
  bool endSearch = false;
  unsigned int blocksCount = this->pieceLength / this->blockSize;
  unsigned startIndex = peer.pieceIndex;

  while (!pieceFound && !endSearch)
  {
    while (!pStatusMtx.try_lock())
      ;
    std::cout << "peer.pieceIndex =" << peer.pieceIndex << std::endl;
    if (peer.pieceIndex == 2704)
    {
      //std::cout << "end "<< std::endl;
    }
    unsigned int pieceByte = peer.pieceIndex / 8;
    unsigned int pieceBit = peer.pieceIndex % 8;

    //false because peer.availablePieces[338] = 240 
    bool piecePresent = (peer.availablePieces[pieceByte] & (128 >> pieceBit)) >0 ? true : false;

//    bool piecePresent = (peer.availablePieces.size() >= (peer.pieceIndex + 1)) ?
//      ((peer.availablePieces[pieceByte] & (1 << pieceBit)) >0 ? true : false) : 
//        false;
    bool pieceNotDownloaded = piecesStatus[peer.pieceIndex] == std::byte(NOT_DOWNLOADED);
    if (pieceNotDownloaded && piecePresent)
    {
      piecesStatus[peer.pieceIndex] = std::byte(DOWNLOADING);
      pieceFound = true;
    }
    else
    { 
      peer.pieceIndex = (++peer.pieceIndex) % piecesNum;
      if (peer.pieceIndex == startIndex)
        endSearch = true;
    }
    pStatusMtx.unlock();
  }

  if (pieceFound)
  {
    int reqsNum = blocksCount < this->parallelReqsNum ? blocksCount : this->parallelReqsNum;
    for (int i = 0; i < reqsNum; i++)
    {
      Message request;
      request.id = REQUEST;
      request.length = 13;
      request.payload = Message::makeRequestPayload(peer.pieceIndex, (i * this->blockSize), this->blockSize);
      std::cout << "Sending1 index=" << peer.pieceIndex << " begin=" << (i * this->blockSize) << std::endl;
      peer.blocksBuffer.status[i] = true;
      peerSession.send(request);
    }
    peer.blocksBuffer.index = reqsNum - 1;
  }
  else //to delete
  {
    std::cout << "No piece found" << std::endl;
  }
  return pieceFound;
}

void Torrent::downloadFromPeer(Peer &peer)
{
  int xxx = this->piecesNum;
  bool availablePieces = false;
  PeerSession peerSession;
  DOWNLOAD_STATUS status = DOWNLOADING;
  unsigned int blocksCount = this->pieceLength / this->blockSize;
  // peerSession.open(peer.ip, peer.port);
  peerSession.open("145.239.206.200", 44444);
  //peerSession.open("73.81.101.130", 51414);
  if (peerSession.handshake(this->infoHash, this->peerId))
    throw TorrentException(HANDSHAKE_ERROR);
  
  Message bitfield = peerSession.receive();
    if (bitfield.id != BITFIELD)
      throw TorrentException(READ_ERROR);
  peer.availablePieces = std::move(bitfield.payload);   
  
  Message interested;
  interested.id = INTERESTED;
  interested.length = 1;
  peerSession.send(interested);

  while (status == DOWNLOADING)
  {
    Message message = peerSession.receive();
    switch (message.id)
    {
      case UNCHOKE:
      {
        std::cout << "UNCHOKE" << std::endl;
        if (peer.status == CHOKED)
        {
          peer.blocksBuffer.reset();
          availablePieces = selectPeace(peerSession, peer);
          peer.status = UNCHOKED;
        }
        break;
      }
      case CHOKE:
      {
        std::cout << "CHOKE" << std::endl;
        if (peer.status == UNCHOKED)
        {
          peer.blocksBuffer.reset();
         peer.status = CHOKED;
        }
        break;
      }
      case HAVE:
      {
        std::cout << "HAVE" << std::endl;
        unsigned int newPieceIndex = message.payload[0] << 3 + message.payload[1] << 2 + message.payload[2] << 1 + message.payload[3];
        unsigned int newPieceByte = newPieceIndex / 8;
        unsigned int newPieceBit = newPieceIndex % 8;
        peer.availablePieces[newPieceByte] &= (1 << newPieceBit);
        if (availablePieces == false)
          availablePieces = selectPeace(peerSession, peer);
        break;
      }
      case PIECE:
      {
        //Add a control to check if the block received is for the exspected piece.
        unsigned int index = (message.payload[0] << 24) + (message.payload[1] << 16) + (message.payload[2] << 8) + (message.payload[3]);
        unsigned int begin = (message.payload[4] << 24) + (message.payload[5] << 16) + (message.payload[6] << 8) + message.payload[7];
        std::cout << "Received index=" << index << " begin=" << begin << std::endl;
        
        peer.blocksBuffer.num++;
        for (int i = 0; i < this->blockSize; i++)
        {
          peer.blocksBuffer.data[i + begin] = message.payload[8 + i];
        }
        peer.blocksBuffer.status[begin / this->blockSize] = true;

        if (peer.blocksBuffer.num == blocksCount)
        {
          std::vector<char> vPieceHash(20);
          for (int i = 0; i < 20; i++)
            vPieceHash[i] = this->piecesHash[(index * 20) + i];
          std::string _tmp(peer.blocksBuffer.data.begin(), peer.blocksBuffer.data.end());
          std::string downloadPieceHash = doSha1(_tmp);
          std::string pieceHash(vPieceHash.begin(), vPieceHash.end());
          if (downloadPieceHash == pieceHash)
          {
            bool _break = false;
            while (!pStatusMtx.try_lock())
              ;
            rcvPiecesNum++;
            std::cout << "Found piece " << peer.pieceIndex << std::endl;
            piecesStatus[peer.pieceIndex] = static_cast<std::byte>(DOWNLOADED);
            while (!pQueueMtx.try_lock())
              ;
            piecesQueue.push(peer.blocksBuffer.data);
            if (rcvPiecesNum == piecesNum)
            {
              status = DOWNLOADED;
              _break = true;
            }
            pQueueMtx.unlock();
            pStatusMtx.unlock();
            if (_break)
              break;
          }
          else
          {
            std::cout << "HASH ERROR " << peer.pieceIndex << std::endl;
            while (!pStatusMtx.try_lock())
              ;
            piecesStatus[peer.pieceIndex] = std::byte(NOT_DOWNLOADED);
            pStatusMtx.unlock();
          }
          peer.blocksBuffer.num = 0;
          peer.blocksBuffer.reset();
          peer.pieceIndex = (++peer.pieceIndex) % piecesNum;
          availablePieces = selectPeace(peerSession, peer);
        }
        else 
        {
          peer.blocksBuffer.index++;
          if (peer.blocksBuffer.index >= blocksCount)
          {
            peer.blocksBuffer.index = 0;
          }
          if (peer.status == UNCHOKED && peer.blocksBuffer.status[peer.blocksBuffer.index] == false)
          {
            Message request;
            request.id = REQUEST;
            request.length = 13;
            request.payload = Message::makeRequestPayload(peer.pieceIndex, (peer.blocksBuffer.index * this->blockSize), this->blockSize);
            std::cout << "Sending2 index=" << peer.pieceIndex << " begin=" << (peer.blocksBuffer.index * this->blockSize) << std::endl;
            peerSession.send(request);
          }
        }
        break;
      }
    }
  }
}

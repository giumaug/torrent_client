#include <string>
#include <cstring>
#include <iostream>
#include <thread>
#include <chrono>
#include <vector>
#include <openssl/sha.h>
#include "bencoding/bencode.hpp"
#include <cpr/cpr.h>
#include "Common.hpp"
#include "Torrent.hpp"
#include "Utils.hpp"
#include "Dht.hpp"

PieceBuffer::PieceBuffer(unsigned int _index, std::vector<char> _data) : index{_index}, data{_data}
{}

Peer::Peer(std::string _ip, unsigned short _port, unsigned int pieceLength, unsigned int blocksCount) : ip{_ip}, port{_port}, blocksBuffer(pieceLength, blocksCount)
{
  status = CHOKED;
}

BlocksBuffer::BlocksBuffer(unsigned int pieceLength, unsigned int blocksCount)
{
  data.resize(pieceLength);
  status.resize(blocksCount);
  this->reset(pieceLength, blocksCount);
}

void BlocksBuffer::reset(unsigned int pieceLength, unsigned int blocksCount)
{
  data.resize(pieceLength);
  status.resize(blocksCount);
  for (auto it = data.begin(); it != data.end(); ++it)
    *it = 0;
  for (auto it = status.begin(); it != status.end(); ++it)
    *it = false;
}

//void Torrent::announce(std::string torrentURL, std::string ip, std::string port, std::string event)
//{
//  try
//  {
//    std::string trackerURL;
//    std::ifstream in(torrentURL);
//    auto decodedTorrent = bencode::decode(in, bencode::no_check_eof);
//    auto keys = std::get<bencode::dict>(decodedTorrent);
//
//    for (auto it = keys.begin(); it != keys.end(); ++it)
//    {
//      if (it->first == "announce")
//      {
//        trackerURL = std::get<bencode::string>(decodedTorrent["announce"]);
//        break;
//      }
//      if (it->first == "announce-list")
//      {
//        // manage announce-list
//      }
//    }
//
//    auto info = decodedTorrent["info"];
//    auto encodedInfo = bencode::encode(info);
//    unsigned int length = std::get<bencode::integer>(info["length"]);
//    this->name = std::get<bencode::string>(info["name"]);
//    this->pieceLength = std::get<bencode::integer>(info["piece length"]);
//    this->infoHash = doSha1(encodedInfo);
//    this->piecesNum = length / this->pieceLength;
//    piecesStatus.resize(this->piecesNum);
//    auto _tmp = std::get<bencode::string>(info["pieces"]);
//    std::vector<char> pieceHash(_tmp.begin(), _tmp.end());
//    this->piecesHash = pieceHash;
//    for (auto i = 0; i < this->piecesNum; i++)
//      piecesStatus[i] = static_cast<std::byte>(NOT_DOWNLOADED);
//
//    cpr::Response r = cpr::Get(cpr::Url{trackerURL},
//                               cpr::Parameters{{"info_hash", infoHash},
//                                               {"peer_id", this->peerId},
//                                               {"ip", ip},
//                                               {"port", port},
//                                               {"uploaded", "0"},
//                                               {"downloaded", "0"},
//                                               {"left", std::to_string(length)},
//                                               {"event", event}});
//
//    std::cout << r.text << std::endl;
//    auto announceResponse = bencode::decode(r.text);
//    this->interval = std::get<bencode::integer>(announceResponse["interval"]);
//    auto peers = std::get<bencode::list>(announceResponse["peers"]);
//
//    for (auto peerIt = peers.begin(); peerIt != peers.end(); ++peerIt)
//    {
//      auto _peerData = std::get<bencode::dict>(*peerIt);
//      std::string _ip = std::get<bencode::string>(_peerData["ip"]);
//      unsigned int _port = (unsigned short)std::get<bencode::integer>(_peerData["port"]);
//
//      this->peers.emplace(std::piecewise_construct,
//                          std::forward_as_tuple(_ip + ":" + std::to_string(_port)),
//                          std::forward_as_tuple(_ip, _port, this->pieceLength, (this->pieceLength / this->blockSize)));
//    }
//  }
//  catch (std::exception &e)
//  {
//    e.what();
//    throw TorrentException(ANNOUNCE_FAILED);
//  }
//}

void Torrent::parseTorrentFile(std::string torrentURL)
{
  try
  {
    std::ifstream in(torrentURL);
    auto decodedTorrent = bencode::decode(in, bencode::no_check_eof);
    auto keys = std::get<bencode::dict>(decodedTorrent);
    auto info = decodedTorrent["info"];
    auto encodedInfo = bencode::encode(info);
    unsigned int length = std::get<bencode::integer>(info["length"]);
    this->name = std::get<bencode::string>(info["name"]);
    this->pieceLength = std::get<bencode::integer>(info["piece length"]);
    this->lastPieceLength = length % this->pieceLength;
    this->infoHash = doSha1(encodedInfo);
    this->piecesNum = length / this->pieceLength + ((length % this->pieceLength) > 0 ? 1 :0);
    piecesStatus.resize(this->piecesNum);
    auto _tmp = std::get<bencode::string>(info["pieces"]);
    std::vector<char> pieceHash(_tmp.begin(), _tmp.end());
    this->piecesHash = pieceHash;
    for (auto i = 0; i < this->piecesNum; i++)
      piecesStatus[i] = static_cast<std::byte>(NOT_DOWNLOADED);
  }
  catch (std::exception &e)
  {
    e.what();
    throw TorrentException(PARSE_FAILED);
  }
}

Torrent::Torrent(unsigned int const _blockSize, unsigned int const _parallelReqsNum) : blockSize{_blockSize}, parallelReqsNum{_parallelReqsNum}
{
  this->peerId = randomSequence(20, 33, 126);
}

//int Torrent::getPeers(std::string ip, unsigned short port)
//{
//  boost::asio::io_context io_context;
//  std::stack<DhtNode> dhtNodeStack;
//  std::string nodeId = makeNodeId();
//  DhtNode dhtNode(std::move(ip), port, std::move(nodeId));
//  dhtNodeStack.push(std::move(dhtNode));
//  boost::asio::steady_timer timer(io_context);  
//  bool timeout_occurred = false;
//
// timer.expires_after(std::chrono::milliseconds(15000));
//  timer.async_wait([&](const boost::system::error_code& ec) 
//  {
//    if (!ec) 
//    {
//      timeout_occurred = true;
//      std::cout << "Timeout on  getPeers" << std::endl;
//    }
//  });
//
//  std::thread run_thread([&]() {
//    io_context.restart();
//    io_context.run();
//  });
//
//  do
//  {
//    DhtNode dhtNode = std::move(dhtNodeStack.top());
//    dhtNodeStack.pop();
//    NodePeer nodePeer = findPeers(this->infoHash, dhtNode.id, dhtNode.ip, dhtNode.port);
//    int counter = 0;
//    if (nodePeer.peers.size() > 0)
//    {
//      std::cout << "found peer list with size" << nodePeer.peers.size() << std::endl;
//      bool inserted = false;
//      for (auto &_peer : nodePeer.peers)
//      {
//        auto [it, _inserted] = this->peers.emplace(std::piecewise_construct,
//                            std::forward_as_tuple(_peer.ip + ":" + std::to_string(_peer.port)),
//                            std::forward_as_tuple(_peer.ip, _peer.port, this->pieceLength, (this->pieceLength / this->blockSize)));
//        //if (inserted) counter++;
//        if (_inserted) inserted = true;
//      }
//      //if (counter > 20) break;
//      if (inserted) break;
//    }
//    if (nodePeer.nodes.size() > 0)
//    {
//      for (auto &dhtNode : nodePeer.nodes)
//      {
//        dhtNodeStack.push(std::move(dhtNode));
//      }
//    }
//    // else throw TorrentException(NO_PEER_FOUND);
//  } while (!dhtNodeStack.empty() && !timeout_occurred);
//  run_thread.join();
//  return 0;
//}

void Torrent::upload()
{
}

void Torrent::download_new(std::string torrentURL, std::string dhtBoostrapNodeIp, uint16_t dhtBoostrapNodePort, std::string downloadedFilePath)
{
  std::vector<std::thread> threads;
  std::stack<DhtNode> dhtNodeStack;
  parseTorrentFile(torrentURL);
  std::thread store(&Torrent::storePieces, this, downloadedFilePath);
  std::string nodeId = makeNodeId();
  DhtNode dhtNode(std::move(dhtBoostrapNodeIp), dhtBoostrapNodePort, std::move(nodeId));
  
  do
  {
    dhtNodeStack.push(std::move(dhtNode));
    do
    {
      DhtNode dhtNode = std::move(dhtNodeStack.top());
      dhtNodeStack.pop();
      NodePeer nodePeer = findPeers(this->infoHash, dhtNode.id, dhtNode.ip, dhtNode.port);
      int counter = 0;
      if (nodePeer.peers.size() > 0)
      {
        std::cout << "found peer list with size" << nodePeer.peers.size() << std::endl;
        bool inserted = false;
        for (auto &_peer : nodePeer.peers)
        {
          threads.emplace_back(&Torrent::downloadFromPeer, this, _peer.ip, _peer.port, this->pieceLength, (this->pieceLength / this->blockSize));
        }
      }
      if (nodePeer.nodes.size() > 0)
      {
        for (auto &dhtNode : nodePeer.nodes)
        {
          dhtNodeStack.push(std::move(dhtNode));
        }
      }
    } 
    while (!dhtNodeStack.empty() && this->status != DOWNLOADED);
  }
  while (this->status != DOWNLOADED);

  for (auto &t : threads)
  {
    std::cout << "join+++++" << std::endl;
    std::cout << "join" << threads.size() << std::endl;
    t.join();
  }
  std::cout << "All threads completed!!!" << std::endl;
  store.join();
}

//void Torrent::download(std::string torrentURL, std::string dhtBoostrapNodeIp, uint16_t dhtBoostrapNodePort, std::string downloadedFilePath)
//{
//  std::vector<std::thread> threads;
//  parseTorrentFile(torrentURL);
//  std::thread store(&Torrent::storePieces, this, downloadedFilePath);
//  do
//  {
//    int swpawnThreads = 0;
//    getPeers(dhtBoostrapNodeIp, dhtBoostrapNodePort);
//    std::cout << "peers size is" << peers.size() << std::endl;
//    for (auto &[key, peer] : peers)
//    {
//      if (!peer.threadRunning)
//      {
//        //93.40.85.121:49352
//        //peer.ip = "93.40.85.121";
//        //peer.port = 49352;
//        threads.emplace_back(&Torrent::downloadFromPeer, this, std::ref(peer));
//        swpawnThreads++;
//      }
//    }
//    std::cout << "swpawnThreads+++ = " << swpawnThreads << std::endl;
//    std::this_thread::sleep_for(std::chrono::seconds(this->interval));
//  }
//
//  while (this->status != DOWNLOADED);
//  for (auto &t : threads)
//  {
//    std::cout << "join+++++" << std::endl;
//    std::cout << "join" << threads.size() << std::endl;
//    t.join();
//  }
//  std::cout << "All threads completed!!!" << std::endl;
//  store.join();
//}

bool Torrent::selectPeace(PeerSession &peerSession, Peer &peer)
{
  bool pieceFound = false;
  bool endSearch = false;
  unsigned int blocksCount = this->pieceLength / this->blockSize;
  unsigned int lastBlocksCount = this->lastPieceLength / this->blockSize;
  unsigned startIndex = peer.pieceIndex;

  while (!this->pStatusMtx.try_lock());
  while (!pieceFound && !endSearch)
  {
    //while (!peer.pStatusMtx.try_lock());
    // std::cout << peer.port << "---" << "peer.pieceIndex =" << peer.pieceIndex << std::endl;
    unsigned int pieceByte = peer.pieceIndex / 8;
    unsigned int pieceBit = peer.pieceIndex % 8;

    // false because peer.availablePieces[338] = 240
    bool piecePresent = (peer.availablePieces[pieceByte] & (128 >> pieceBit)) > 0 ? true : false;

    //    bool piecePresent = (peer.availablePieces.size() >= (peer.pieceIndex + 1)) ?
    //      ((peer.availablePieces[pieceByte] & (1 << pieceBit)) >0 ? true : false) :
    //        false;
    
    bool pieceNotDownloaded = piecesStatus[peer.pieceIndex] == std::byte(NOT_DOWNLOADED);
    if (pieceNotDownloaded && piecePresent)
    {
      piecesStatus[peer.pieceIndex] = std::byte(DOWNLOADING);
      pieceFound = true;
      peer.blocksBuffer.selectedPiece = peer.pieceIndex;
    }
    else
    {
      peer.pieceIndex = (++peer.pieceIndex) % piecesNum;
      if (peer.pieceIndex == startIndex)
      {
        endSearch = true;
        peer.blocksBuffer.selectedPiece = -1;
      }
    }
    //peer.pStatusMtx.unlock();
  }
  this->pStatusMtx.unlock();

  if (pieceFound)
  {
    int blocks = peer.pieceIndex == (piecesNum) - 1 ? lastBlocksCount : blocksCount;
    int lenght = peer.pieceIndex == (piecesNum) - 1 ? this->lastPieceLength : this->pieceLength;
    int reqsNum = blocks < this->parallelReqsNum ? blocks : this->parallelReqsNum;
    peer.blocksBuffer.reset(lenght, blocks);
    for (int i = 0; i < reqsNum; i++)
    {
      Message request;
      request.id = REQUEST;
      request.length = 13;
      request.payload = Message::makeRequestPayload(peer.pieceIndex, (i * this->blockSize), this->blockSize);
      
      while (!this->printMtx.try_lock());
      std::cout << peer.ip << ":" << peer.port << "---" << "Sending1 index=" << peer.pieceIndex << " begin=" << (i * this->blockSize) << std::endl;
      this->printMtx.unlock();
      peer.blocksBuffer.status[i] = true;
      peerSession.send(request);
    }
    peer.blocksBuffer.index = reqsNum - 1;
  }
  else // to delete
  {
    while (!this->printMtx.try_lock());
    std::cout << peer.port << "---" << "No piece found" << std::endl;
    this->printMtx.unlock();
  }
  return pieceFound;
}

void Torrent::downloadFromPeer(std::string ip, unsigned short port, unsigned int pieceLength, unsigned int blocksCount)
{
  Peer peer(ip, port, pieceLength, blocksCount);
  try
  {
    peer.threadRunning = true;
    bool availablePieces = false;
    PeerSession peerSession;
    // DOWNLOAD_STATUS status = DOWNLOADING;
    unsigned int blocksCount = this->pieceLength / this->blockSize;
    unsigned int lastPieceBlocksCount = this->lastPieceLength / this->blockSize;
    std::cout << "calling " << peer.ip << ":" << peer.port << std::endl;
    peerSession.open(peer.ip, peer.port);
    // peerSession.open("145.239.206.200", 44444);
    // peerSession.open("79.135.104.8", 33280);new
    if (!peerSession.handshake(this->infoHash, this->peerId))
      throw TorrentException(HANDSHAKE_ERROR);
    while (!this->statusMtx.try_lock());
    if (status != DOWNLOADING && status != DOWNLOADED)
      status = DOWNLOADING;
    this->statusMtx.unlock();  

    Message bitfield = peerSession.receive();
    if (bitfield.id != BITFIELD)
      throw TorrentException(READ_ERROR);
    peer.availablePieces = std::move(bitfield.payload);

    Message interested;
    interested.id = INTERESTED;
    interested.length = 1;
    peerSession.send(interested);

    std::cout << "thread" << peer.ip <<":" << peer.port << "started" << std::endl;
    bool exit = false;
    while (status == DOWNLOADING && !exit)
    {
      Message message = peerSession.receive();
      switch (message.id)
      {
        case UNCHOKE:
        {
          while (!this->printMtx.try_lock());
          std::cout << peer.port << "---" << "UNCHOKE" << std::endl;
          this->printMtx.unlock();
          if (peer.status == CHOKED)
          {
            //peer.blocksBuffer.reset();
            availablePieces = selectPeace(peerSession, peer);
            peer.status = UNCHOKED;
          }
          break;
        }
        case EMPTY:
        {
          while (!this->printMtx.try_lock());
          std::cout << peer.port << "---" << "EMPTY" << std::endl;
          std::cout << "status is" << status << std::endl;
          this->printMtx.unlock();
          //peer.blocksBuffer.reset();
          while (!this->pStatusMtx.try_lock());
          int selectedPiece = peer.blocksBuffer.selectedPiece;
          if (selectedPiece != -1)
          {
            piecesStatus[selectedPiece] = std::byte(NOT_DOWNLOADED);
            peer.blocksBuffer.selectedPiece = -1;
            while (!this->printMtx.try_lock());
            std::cout << "releasing piece" << selectedPiece << std::endl;
            this->printMtx.unlock();
          }
          this->pStatusMtx.unlock();
          exit = true;
          break;
        }
        case CHOKE:
        {
          while (!this->printMtx.try_lock());
          std::cout << peer.port << "---" << "CHOKE" << std::endl;
          std::cout << "status is" << status << std::endl;
          this->printMtx.unlock();
          if (peer.status == UNCHOKED)
          {
            //peer.blocksBuffer.reset();
            peer.status = CHOKED;
            while (!this->pStatusMtx.try_lock());
            int selectedPiece = peer.blocksBuffer.selectedPiece;
            if (selectedPiece != -1)
            {
             piecesStatus[selectedPiece] = std::byte(NOT_DOWNLOADED);
             peer.blocksBuffer.selectedPiece = -1;
             while (!this->printMtx.try_lock());
             std::cout << "releasing piece" << peer.pieceIndex << std::endl;
             this->printMtx.unlock();
            }
            this->pStatusMtx.unlock();
          }
          break;
        }
        case HAVE:
        {
          //std::cout << peer.port << "---" << "HAVE" << std::endl;
          unsigned int newPieceIndex = (message.payload[0] << 24) + (message.payload[1] << 16) + (message.payload[2] << 8) + message.payload[3];
          unsigned int newPieceByte = newPieceIndex / 8;
          unsigned int newPieceBit = newPieceIndex % 8;

          while (!this->printMtx.try_lock());
          std::cout << peer.port << "---" << "HAVE" << std::endl;
          std::cout << "newPieceIndex is " << newPieceIndex << std::endl;
          std::cout << "newPieceByte is " << newPieceByte << std::endl;
          std::cout << "newPieceBit is " << newPieceBit << std::endl;
          this->printMtx.unlock();

          peer.availablePieces[newPieceByte] &= (1 << newPieceBit);
          if (availablePieces == false && peer.status == UNCHOKED)
            availablePieces = selectPeace(peerSession, peer);
          break;
        }
        case PIECE:
        {
          unsigned int blocksCount = this->pieceLength / this->blockSize;
          unsigned int lastBlocksCount = this->lastPieceLength / this->blockSize;
          int blocks = peer.pieceIndex == (piecesNum - 1) ? lastBlocksCount : blocksCount;
          // Add a control to check if the block received is for the exspected piece.
          unsigned int index = (message.payload[0] << 24) + (message.payload[1] << 16) + (message.payload[2] << 8) + (message.payload[3]);
          unsigned int begin = (message.payload[4] << 24) + (message.payload[5] << 16) + (message.payload[6] << 8) + message.payload[7];
          
          while (!this->printMtx.try_lock());
          std::cout << peer.ip << ":" << peer.port << "---" << "Received index=" << index << " begin=" << begin << std::endl;
          this->printMtx.unlock();

          if (peer.pieceIndex == index)
          {
            peer.blocksBuffer.num++;
            for (int i = 0; i < this->blockSize; i++)
            {
              peer.blocksBuffer.data[i + begin] = message.payload[8 + i];
            }
            peer.blocksBuffer.status[begin / this->blockSize] = true;

            if (peer.blocksBuffer.num == blocks)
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
                while (!this->pStatusMtx.try_lock())
                ;
                rcvPiecesNum++;
                
                while (!this->printMtx.try_lock());
                std::cout << peer.port << "---" << "Found piece " << peer.pieceIndex << std::endl;
                this->printMtx.unlock();
                
                piecesStatus[peer.pieceIndex] = static_cast<std::byte>(DOWNLOADED);
                this->pStatusMtx.unlock();
                while (!pQueueMtx.try_lock())
                  ;
                //PieceBuffer pieceBuffer(peer.pieceIndex, std::move(peer.blocksBuffer.data));
                PieceBuffer pieceBuffer(peer.pieceIndex, peer.blocksBuffer.data);
                this->piecesQueue.push(pieceBuffer);
                if (rcvPiecesNum == piecesNum)
                {
                  while (!this->statusMtx.try_lock());
                  status = DOWNLOADED;
                  this->statusMtx.unlock(); 
                  _break = true;
                }
                pQueueMtx.unlock();
                //peer.pStatusMtx.unlock();
                if (_break)
                  break;
              }
              else
              {
                std::cout << peer.port << "---" << "HASH ERROR " << peer.pieceIndex << std::endl;
                while (!this->pStatusMtx.try_lock())
                  ;
                piecesStatus[peer.pieceIndex] = std::byte(NOT_DOWNLOADED);

                this->pStatusMtx.unlock();
              }
              peer.blocksBuffer.num = 0;
              //peer.blocksBuffer.reset();
              peer.pieceIndex = (++peer.pieceIndex) % piecesNum;
              availablePieces = selectPeace(peerSession, peer);
            }
            else
            {
              peer.blocksBuffer.index++;
              if (peer.blocksBuffer.index >= blocks)
              {
                peer.blocksBuffer.index = 0;
              }
              if (peer.status == UNCHOKED && peer.blocksBuffer.status[peer.blocksBuffer.index] == false)
              {
                Message request;
                request.id = REQUEST;
                request.length = 13;
                request.payload = Message::makeRequestPayload(peer.pieceIndex, (peer.blocksBuffer.index * this->blockSize), this->blockSize);
                
                while (!this->printMtx.try_lock());
                std::cout << peer.ip << ":" << peer.port << "---" << "Sending2 index=" << peer.pieceIndex << " begin=" << (peer.blocksBuffer.index * this->blockSize) << std::endl;
                this->printMtx.unlock();
                
                peerSession.send(request);
              }
            }
          }
          break;
        }
      }
    }
  } 
  catch (TorrentException &ex)
  {
    while (!this->printMtx.try_lock());
    std::cout << "Exception-1 on peer" << peer.ip << ":" << peer.port << std::endl;
    std::cout << ex.description() << std::endl;
    this->printMtx.unlock();
  }
  catch (const std::exception &ex)
  {
     while (!this->printMtx.try_lock());
    std::cout << "Exception-2 on peer" << peer.ip << ":" << peer.port << std::endl;
    std::cout << ex.what() << std::endl;
    this->printMtx.unlock();
  }
  catch (...)
  {
     while (!this->printMtx.try_lock());
    std::cout << "Exception-3 on peer" << peer.ip << ":" << peer.port << std::endl;
    this->printMtx.unlock();
  }
  //this->peers.erase(peer.ip + ":" + std::to_string(peer.port));
  while (!this->printMtx.try_lock());
  std::cout << "thread" << peer.ip <<":" << peer.port << "completed" << std::endl;
  this->printMtx.unlock();
}

void Torrent::storePieces(std::string downloadedFilePath)
{
  unsigned int storedPieces = 0;
  std::string fileName = downloadedFilePath + "/" + name;

  std::ofstream fileDesc{fileName, std::ios::binary};
  if (!fileDesc)
  {
    throw TorrentException(HANDSHAKE_ERROR);
  }

  while (storedPieces < this->piecesNum)
  // while (storedPieces < 100)
  {
    while (!pQueueMtx.try_lock())
      ;
    if (!this->piecesQueue.empty())
    {
      PieceBuffer pieceBuffer = std::move(this->piecesQueue.front());
      this->piecesQueue.pop();
      
      while (!this->printMtx.try_lock());
      std::cout << "storing piece:" << pieceBuffer.index << std::endl;
      this->printMtx.unlock();

      pQueueMtx.unlock();
      fileDesc.seekp(pieceBuffer.index * this->pieceLength);
      fileDesc.write(pieceBuffer.data.data(), pieceBuffer.data.size());
      storedPieces++;
    }
    else
    {
      pQueueMtx.unlock();
      std::this_thread::sleep_for(std::chrono::seconds(1));
    }
  }
  fileDesc.close();
  std::cout << "store completed!!!" << std::endl;
}

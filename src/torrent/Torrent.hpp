#include <string>
#include <vector>
#include <mutex>
#include <queue>
#include "Message.hpp"

enum DOWNLOAD_STATUS
{
  NOT_DOWNLOADED,
  DOWNLOADING,
  DOWNLOADED
};

struct BlocksBuffer
{
  std::vector<char> data;
  std::vector<bool> status;
  unsigned int num = 0;
  unsigned int index = 0;
  public:
    BlocksBuffer(unsigned int pieceLength, unsigned int blocksCount);
    void reset();
};

enum PEER_STATUS
{
  CHOKED,
  UNCHOKED
};

struct Peer
{
  unsigned short port;
  std::string ip;
  unsigned int pieceIndex = 0;
  BlocksBuffer blocksBuffer;
  PEER_STATUS status;
  std::vector<unsigned char> availablePieces;
  public:
    Peer(std::string ip, unsigned short port, unsigned int pieceLength, unsigned int blocksCount);
};

class Torrent
{
public:
  Torrent(unsigned int const blockSize, unsigned int const parallelReqsNum);
  void announce(std::string torrentURL, std::string ip, std::string port);
  void upload();
  void download();

private:
  void downloadFromPeer(Peer &peer);
  bool selectPeace(PeerSession &peerSession, Peer &peer);
  std::string peerId;
  std::string infoHash;
  std::vector<Peer> peers;
  std::vector<std::byte> piecesStatus;
  unsigned int pieceLength;
  unsigned int piecesNum;
  unsigned int rcvPiecesNum = 0;
  DOWNLOAD_STATUS status;
  std::vector<char> piecesHash;
  std::queue<std::vector<char>> piecesQueue;
  std::mutex pStatusMtx;
  std::mutex pQueueMtx;
  std::mutex statusMtx;
  unsigned int const blockSize;       // 16384;
  unsigned int const parallelReqsNum; // = 5;
};

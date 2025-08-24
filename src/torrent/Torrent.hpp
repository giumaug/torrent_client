#include <string>

constexpr auto wrong_payload = "Wrong payload.";
constexpr auto connect_failed = "Open session failed.";
constexpr auto read_error = "Read error.";
constexpr auto write_error = "Write error.";
constexpr auto handshake_error = "Write error.";
constexpr auto generic_error = "Generic error.";

enum EX_CODE
{
	WRONG_PAYLOAD,
	OPEN_SESSION_FAILED,
	READ_ERROR,
	WRITE_ERROR,
	HANDSHAKE_ERROR,
	GENERIC_ERROR,
};

class TorrentException {
  public:
    TorrentException (EX_CODE _ex) : ex(_ex) {};
    ~TorrentException (){};
    std::string description() {
	  std::string errorDesc;	 
        switch(ex) {
          case OPEN_SESSION_FAILED:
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

enum PIECE_STATUS
{
	NOT_DOWNLOADED,
	DOWNLOADING,
	DOWNLOADED
};

struct Peer {
  unsigned short port;
  std::string ip;
};

class Torrent {
  public:
    Torrent();
    void announce(std::string torrentURL, std::string ip, std::string port);
    void upload();
    void download();
  private
    std::string peerId;
    std::string infoHash; 
    std::vector<Peer> peerList;
    std::vector<std::byte> piecesStatus;
    std::mutext pStatusMtx;
    unsigned int pieceLength;
    unsigned int piecesNum;
    static unsigned int const blockSize = 16384;
};



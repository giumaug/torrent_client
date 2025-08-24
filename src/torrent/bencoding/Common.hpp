#include <string>

constexpr auto wrong_payload = "Wrong payload.";
constexpr auto connect_failed = "Open session failed.";
constexpr auto connect_failed = "Close session failed.";
constexpr auto read_error = "Read error.";
constexpr auto write_error = "Write error.";
constexpr auto handshake_error = "Handshake error";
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

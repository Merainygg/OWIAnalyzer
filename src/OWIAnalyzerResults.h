#ifndef OWI_ANALYZER_RESULTS
#define OWI_ANALYZER_RESULTS

#include <AnalyzerResults.h>

class OWIAnalyzer;
class OWIAnalyzerSettings;

enum OWIFrameType { StartPulse, WriteZeroBit, WriteOneBit, ReadLeadPulse, StopPulse, UnknownPulse, ErrorPulse };
enum OWIErrorType { TimingError };

class OWIAnalyzerResults : public AnalyzerResults
{
public:
	OWIAnalyzerResults( OWIAnalyzer* analyzer, OWIAnalyzerSettings* settings );
	virtual ~OWIAnalyzerResults();

	virtual void GenerateBubbleText( U64 frame_index, Channel& channel, DisplayBase display_base );
	virtual void GenerateExportFile( const char* file, DisplayBase display_base, U32 export_type_user_id );

	virtual void GenerateFrameTabularText(U64 frame_index, DisplayBase display_base );
	virtual void GeneratePacketTabularText( U64 packet_id, DisplayBase display_base );
	virtual void GenerateTransactionTabularText( U64 transaction_id, DisplayBase display_base );

protected: //functions

protected:  //vars
	OWIAnalyzerSettings* mSettings;
	OWIAnalyzer* mAnalyzer;
	std::string FrameToString(Frame frame, DisplayBase display_base);
	void InitializeTypeMap(void);
};

#endif //OWI_ANALYZER_RESULTS

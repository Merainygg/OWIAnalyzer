#ifndef OWI_ANALYZER_H
#define OWI_ANALYZER_H

#include <Analyzer.h>
#include "OWIAnalyzerResults.h"
#include "OWISimulationDataGenerator.h"

class OWIAnalyzerSettings;
class ANALYZER_EXPORT OWIAnalyzer : public Analyzer2
{
public:
	OWIAnalyzer();
	virtual ~OWIAnalyzer();

	virtual void SetupResults();
	virtual void WorkerThread();

	virtual U32 GenerateSimulationData( U64 newest_sample_requested, U32 sample_rate, SimulationChannelDescriptor** simulation_channels );
	virtual U32 GetMinimumSampleRateHz();

	virtual const char* GetAnalyzerName() const;
	virtual bool NeedsRerun();

protected: //vars
	std::auto_ptr< OWIAnalyzerSettings > mSettings;
	std::auto_ptr< OWIAnalyzerResults > mResults;
	AnalyzerChannelData* mSerial;

	OWISimulationDataGenerator mSimulationDataGenerator;
	bool mSimulationInitilized;
	U32 mSampleRateHz;
	bool mPacketOpen;

private:
	void addOWIPulse( U32 high_time_us, U32 low_time_us, enum OWIFrameType type, U64 start, U64 end );
	void addErrorFrame( U32 high_time_us, U32 low_time_us, U64 start, U64 end, OWIErrorType error_type );
	void addFrame( const Frame& frame );
	void startPacketIfNeeded();
};

extern "C" ANALYZER_EXPORT const char* __cdecl GetAnalyzerName();
extern "C" ANALYZER_EXPORT Analyzer* __cdecl CreateAnalyzer( );
extern "C" ANALYZER_EXPORT void __cdecl DestroyAnalyzer( Analyzer* analyzer );

#endif //OWI_ANALYZER_H

#ifndef OWI_SIMULATION_DATA_GENERATOR
#define OWI_SIMULATION_DATA_GENERATOR

#include <SimulationChannelDescriptor.h>
#include <string>
class OWIAnalyzerSettings;

class OWISimulationDataGenerator
{
public:
	OWISimulationDataGenerator();
	~OWISimulationDataGenerator();

	void Initialize( U32 simulation_sample_rate, OWIAnalyzerSettings* settings );
	U32 GenerateSimulationData( U64 newest_sample_requested, U32 sample_rate, SimulationChannelDescriptor** simulation_channel );

protected:
	OWIAnalyzerSettings* mSettings;
	U32 mSimulationSampleRateHz;

protected:
	void CreateSimulationFrame();
	void AddPulse( U32 high_time_us, U32 low_time_us );
	void AddStopPulse( U32 trailing_low_time_us );

	SimulationChannelDescriptor mSerialSimulationData;

};
#endif //OWI_SIMULATION_DATA_GENERATOR

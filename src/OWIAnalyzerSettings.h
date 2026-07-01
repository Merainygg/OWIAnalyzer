#ifndef OWI_ANALYZER_SETTINGS
#define OWI_ANALYZER_SETTINGS

#include <AnalyzerSettings.h>
#include <AnalyzerTypes.h>

class OWIAnalyzerSettings : public AnalyzerSettings
{
public:
	OWIAnalyzerSettings();
	virtual ~OWIAnalyzerSettings();

	virtual bool SetSettingsFromInterfaces();
	void UpdateInterfacesFromSettings();
	virtual void LoadSettings( const char* settings );
	virtual const char* SaveSettings();

	Channel mInputChannel;

protected:
	std::auto_ptr< AnalyzerSettingInterfaceChannel >	mInputChannelInterface;
};

#endif //OWI_ANALYZER_SETTINGS

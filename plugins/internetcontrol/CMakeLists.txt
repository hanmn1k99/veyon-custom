include(BuildVeyonPlugin)

build_veyon_plugin(internetcontrol
	NAME InternetControl
	SOURCES
	HostsFileController.cpp
	HostsFileController.h
	InternetControlFeaturePlugin.cpp
	InternetControlFeaturePlugin.h
	WebsiteFilterDialog.cpp
	WebsiteFilterDialog.h
	WindowsFirewallController.cpp
	WindowsFirewallController.h
	)

if(VEYON_BUILD_WINDOWS)
	target_link_libraries(internetcontrol PRIVATE ole32 oleaut32)
endif()

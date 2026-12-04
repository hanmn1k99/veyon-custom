include(BuildVeyonPlugin)

build_veyon_plugin(softwaremanagement
	NAME SoftwareManagement
	SOURCES
	RemoteInstallDialog.cpp
	RemoteInstallDialog.h
	RemoteUninstallDialog.cpp
	RemoteUninstallDialog.h
	SoftwareEntry.h
	SoftwareManagementPlugin.cpp
	SoftwareManagementPlugin.h
	WindowsSoftwareManager.cpp
	WindowsSoftwareManager.h
	softwaremanagement.qrc
	)

if(VEYON_BUILD_WINDOWS)
	target_link_libraries(softwaremanagement PRIVATE advapi32)
endif()

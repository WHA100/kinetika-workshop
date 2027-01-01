cmake_minimum_required(VERSION 3.18)
project(Kinetika VERSION 2.36 LANGUAGES CXX OBJCXX)
if(NOT APPLE)
  message(FATAL_ERROR "Use the windows directory for Windows builds.")
endif()
set(CMAKE_SKIP_RPATH TRUE)
set_source_files_properties(Kinetika.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
add_executable(Kinetika MACOSX_BUNDLE src/main.cpp src/trackpad.mm src/lab/record.mm Kinetika.icns)
set_target_properties(Kinetika PROPERTIES OBJCXX_STANDARD 20)
add_executable(PhysicsTests src/tests/tests.cpp)
add_executable(InteractionTests src/tests/interaction_tests.cpp)
# Header-only components. The command-line reference runner needs no window or GPU.
foreach(layer Core Workshop Systems Physics Game)
  string(TOLOWER "${layer}" folder)
  add_library(Kinetika${layer} INTERFACE)
  add_library(Kinetika::${layer} ALIAS Kinetika${layer})
  target_include_directories(Kinetika${layer} INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src/${folder}")
endforeach()
target_compile_features(KinetikaCore INTERFACE cxx_std_20)
target_include_directories(KinetikaCore SYSTEM INTERFACE libs/include)
set(KINETIKA_LIBRARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs" CACHE PATH "Directory containing the macOS static dependencies")
target_link_directories(KinetikaCore INTERFACE "${KINETIKA_LIBRARY_DIR}")
target_link_libraries(KinetikaCore INTERFACE BulletDynamics BulletCollision LinearMath)
target_link_libraries(KinetikaWorkshop INTERFACE Kinetika::Core)
target_link_libraries(KinetikaSystems INTERFACE Kinetika::Workshop)
target_link_libraries(KinetikaPhysics INTERFACE Kinetika::Systems)
target_link_libraries(KinetikaGame INTERFACE Kinetika::Physics raylib "-framework Cocoa" "-framework IOKit" "-framework CoreVideo" "-framework OpenGL")
add_executable(KinetikaReference src/lab/reference.cpp)
target_link_libraries(KinetikaReference PRIVATE Kinetika::Physics)
target_link_libraries(PhysicsTests PRIVATE Kinetika::Physics)
target_link_libraries(InteractionTests PRIVATE Kinetika::Game)
target_link_libraries(Kinetika PRIVATE Kinetika::Game z "-framework AVFoundation" "-framework CoreMedia")
set_source_files_properties(src/lab/record.mm PROPERTIES COMPILE_FLAGS "-fobjc-arc")
enable_testing()
add_test(NAME ArticulatedTrucks COMMAND InteractionTests haul)
add_test(NAME SoftCargoAndImpact COMMAND InteractionTests cargo)
add_test(NAME RailFreight COMMAND InteractionTests train)
add_test(NAME RocketControl COMMAND InteractionTests rockets)
add_test(NAME TrackpadControls COMMAND InteractionTests pad)
add_test(NAME NewParts COMMAND InteractionTests extra)
add_test(NAME LongFlight COMMAND InteractionTests air)
add_test(NAME FlightTerrain COMMAND InteractionTests scene)
set_tests_properties(FlightTerrain PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" RUN_SERIAL TRUE)
add_test(NAME RunwaySprint COMMAND InteractionTests sprint)
add_test(NAME CrashReplay COMMAND InteractionTests replay)
add_test(NAME WorkshopDraft COMMAND InteractionTests editor)
add_test(NAME MirrorAndBalance COMMAND InteractionTests mirrorAndBalance)
add_test(NAME DriverAndPedestrian COMMAND InteractionTests player)
add_test(NAME PhysicsAndSaves COMMAND PhysicsTests)
add_test(NAME ControlledCrashes COMMAND PhysicsTests bench)
add_test(NAME FragmentContacts COMMAND PhysicsTests FragmentContacts)
add_test(NAME ForgePhysics COMMAND PhysicsTests ForgePhysics)
add_test(NAME ForgeWater COMMAND PhysicsTests ForgeWater)
add_test(NAME TimedCircuit COMMAND PhysicsTests lap)
add_test(NAME Components COMMAND PhysicsTests components)
set_target_properties(Kinetika PROPERTIES MACOSX_BUNDLE_ICON_FILE "Kinetika.icns" MACOSX_BUNDLE_GUI_IDENTIFIER "local.workshop.kinetika" MACOSX_BUNDLE_BUNDLE_VERSION "2.36" MACOSX_BUNDLE_SHORT_VERSION_STRING "2.36" MACOSX_BUNDLE_BUNDLE_NAME "Kinetika")
add_custom_target(PackageGame ALL
 COMMAND ${CMAKE_COMMAND} -E rm -rf "${CMAKE_CURRENT_BINARY_DIR}/SignatureStage/Contents"
 COMMAND ${CMAKE_COMMAND} -E rm -rf "$<TARGET_BUNDLE_DIR:Kinetika>/Contents/Resources/source" "$<TARGET_BUNDLE_DIR:Kinetika>/Contents/Resources/assets" "$<TARGET_BUNDLE_DIR:Kinetika>/Contents/Resources/licenses"
 COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_BUNDLE_DIR:Kinetika>/Contents/Resources/assets"
 COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/licenses" "$<TARGET_BUNDLE_DIR:Kinetika>/Contents/Resources/licenses"
 COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/src" "$<TARGET_BUNDLE_DIR:Kinetika>/Contents/Resources/source/src"
 COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" "$<TARGET_BUNDLE_DIR:Kinetika>/Contents/Resources/source"
 COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/LAB.md" "$<TARGET_BUNDLE_DIR:Kinetika>/Contents/Resources"
 COMMAND ${CMAKE_COMMAND} -E copy_directory "$<TARGET_BUNDLE_DIR:Kinetika>/Contents" "${CMAKE_CURRENT_BINARY_DIR}/SignatureStage/Contents"
 COMMAND codesign --force --sign - "${CMAKE_CURRENT_BINARY_DIR}/SignatureStage"
 COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_BINARY_DIR}/SignatureStage/Contents" "$<TARGET_BUNDLE_DIR:Kinetika>/Contents"
 COMMAND codesign --verify "$<TARGET_BUNDLE_DIR:Kinetika>"
 DEPENDS Kinetika VERBATIM)
add_test(NAME SoftBodyCatalog COMMAND InteractionTests catalog)
add_test(NAME PointerForceAndPlasticity COMMAND InteractionTests pull)
add_test(NAME PowertrainsAndSprint COMMAND InteractionTests motors)
add_test(NAME FourCarCrashMatrix COMMAND InteractionTests garage)
add_test(NAME FrameAndMountFailure COMMAND InteractionTests damage)
add_test(NAME OffsetPoleAndReverse COMMAND InteractionTests offset)
add_test(NAME FragmentReplay COMMAND InteractionTests debris)
add_test(NAME CompleteFleetCrashMatrix COMMAND InteractionTests fleet)
add_test(NAME AircraftAndHover COMMAND InteractionTests pilot)
add_test(NAME TankAndRange COMMAND InteractionTests armor)
add_test(NAME WeaponsAndMeshImpact COMMAND InteractionTests guns)
set_tests_properties(WeaponsAndMeshImpact PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME FractureEveryPart COMMAND InteractionTests materials)
set_tests_properties(FractureEveryPart PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME SecondaryDamageAndTotalLoss COMMAND InteractionTests secondary)
add_test(NAME WreckMassAndStability COMMAND InteractionTests mass)

add_test(NAME SharedMapAndStandaloneParts COMMAND InteractionTests shared)
add_test(NAME DriftAndParking COMMAND InteractionTests drift)
add_test(NAME ClimateAndTraction COMMAND InteractionTests climate)
add_test(NAME AddedWeaponsAndTargets COMMAND InteractionTests newguns)
add_test(NAME WindAndShelter COMMAND InteractionTests prevailingWind)
add_test(NAME AircraftAndRocketCrosswinds COMMAND InteractionTests airDrift)
add_test(NAME ProjectileDrift COMMAND InteractionTests projectileWind)
add_test(NAME AnalogKeyResponse COMMAND InteractionTests smoothKeys)
add_test(NAME FreeFallAllVehicles COMMAND InteractionTests freeFallFleet)
add_test(NAME ParkingAndCargoLift COMMAND InteractionTests levelsAndLift)
add_test(NAME CascadeLandings COMMAND InteractionTests cascadeCourse)

# Rerun the short reference suite when the headless executable or its
# dependencies change, including the physics and vehicle data headers.
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/sanity/passed"
 COMMAND $<TARGET_FILE:KinetikaReference> "${CMAKE_CURRENT_BINARY_DIR}/sanity"
 COMMAND ${CMAKE_COMMAND} -E touch "${CMAKE_CURRENT_BINARY_DIR}/sanity/passed"
 DEPENDS KinetikaReference VERBATIM)
add_custom_target(ReferenceGate ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/sanity/passed")
add_dependencies(PackageGame ReferenceGate)
add_test(NAME LogicGraph COMMAND PhysicsTests LogicGraph)
add_test(NAME LogicPersistence COMMAND PhysicsTests LogicPersistence)
add_test(NAME LogicDrive COMMAND PhysicsTests LogicDrive)
add_test(NAME LogicIsolation COMMAND PhysicsTests LogicIsolation)
add_test(NAME PhysicalReferenceExperiments COMMAND KinetikaReference "${CMAKE_CURRENT_BINARY_DIR}/validation")
add_test(NAME AgentExport COMMAND /usr/bin/python3 "${CMAKE_CURRENT_SOURCE_DIR}/src/lab/check_export.py" "$<TARGET_FILE:Kinetika>")
set_tests_properties(AgentExport PROPERTIES RUN_SERIAL TRUE TIMEOUT 240)

add_executable(LogicTests src/tests/logic_tests.cpp)
target_link_libraries(LogicTests PRIVATE Kinetika::Physics)
add_test(NAME LogicGraphAndRuntime COMMAND LogicTests)

add_executable(ElectricalTests src/tests/electrical_tests.cpp)
target_link_libraries(ElectricalTests PRIVATE Kinetika::Physics)
add_test(NAME ElectricalNetworkBalance COMMAND ElectricalTests)

add_executable(FluidsTests src/tests/fluids_tests.cpp)
target_link_libraries(FluidsTests PRIVATE Kinetika::Physics)
add_test(NAME FluidAndThermalBalance COMMAND FluidsTests)

add_executable(TransmissionTests src/tests/transmission_tests.cpp)
target_link_libraries(TransmissionTests PRIVATE Kinetika::Physics)
add_test(NAME TransmissionAndFluidsPersistence COMMAND TransmissionTests)

add_executable(StructureTests src/tests/structure_tests.cpp)
target_link_libraries(StructureTests PRIVATE Kinetika::Physics)
add_test(NAME StructuralStabilityAndFailure COMMAND StructureTests)

add_executable(WorldTests src/tests/world_tests.cpp)
target_link_libraries(WorldTests PRIVATE Kinetika::Physics)
add_test(NAME WorldWaterAndSoil COMMAND WorldTests)

add_executable(ScenarioTests src/tests/scenario_tests.cpp)
target_compile_features(ScenarioTests PRIVATE cxx_std_20)
add_test(NAME ScenarioPersistenceAndGoals COMMAND ScenarioTests)

add_test(NAME DropRigAnalytical COMMAND /usr/bin/python3 "${CMAKE_CURRENT_SOURCE_DIR}/src/tests/rig_test.py" "$<TARGET_FILE:Kinetika>")
set_tests_properties(DropRigAnalytical PROPERTIES RUN_SERIAL TRUE TIMEOUT 120)

add_test(NAME AeroRigAnalytical COMMAND /usr/bin/python3 "${CMAKE_CURRENT_SOURCE_DIR}/src/tests/aero_test.py" "$<TARGET_FILE:Kinetika>")
set_tests_properties(AeroRigAnalytical PROPERTIES RUN_SERIAL TRUE TIMEOUT 120)

add_executable(TransportTests src/tests/transport_tests.cpp)
target_link_libraries(TransportTests PRIVATE Kinetika::Physics)
add_test(NAME TransportClasses COMMAND TransportTests)

add_executable(HydraulicTests src/tests/hydraulics_tests.cpp)
target_link_libraries(HydraulicTests PRIVATE Kinetika::Physics)
add_test(NAME HydraulicNetworkBalance COMMAND HydraulicTests)

add_executable(PneumaticTests src/tests/pneumatics_tests.cpp)
target_link_libraries(PneumaticTests PRIVATE Kinetika::Physics)
add_test(NAME PneumaticNetworkBalance COMMAND PneumaticTests)

add_executable(FatigueTests src/tests/fatigue_tests.cpp)
target_link_libraries(FatigueTests PRIVATE Kinetika::Physics)
add_test(NAME FatigueCyclesAndPersistence COMMAND FatigueTests)

add_executable(ThermalTests src/tests/thermal_tests.cpp)
target_link_libraries(ThermalTests PRIVATE Kinetika::Physics)
add_test(NAME ThermalNetworkConservation COMMAND ThermalTests)
add_test(NAME TemperatureDiagnostics COMMAND InteractionTests temperatureDiagnostics)
add_test(NAME ProceduralPartWorkshop COMMAND InteractionTests proceduralWorkshop)
add_test(NAME GeneratedProfilePhysics COMMAND InteractionTests generatedProfilePhysics)
add_test(NAME HollowProfilePhysics COMMAND InteractionTests hollowProfilePhysics)
add_test(NAME CustomCompoundPhysics COMMAND InteractionTests customCompoundPhysics)

add_executable(ForgeFleet src/tests/forge_fleet.cpp)
target_link_libraries(ForgeFleet PRIVATE Kinetika::Physics)
add_test(NAME ForgeFleet COMMAND ForgeFleet)
set_tests_properties(ForgeFleet PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(KplPatterns src/tests/kpl_patterns.cpp)
target_link_libraries(KplPatterns PRIVATE Kinetika::Physics)
add_test(NAME KplPatterns COMMAND KplPatterns)

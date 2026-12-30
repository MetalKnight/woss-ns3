/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2015 2027 Federico Guerra
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Author: Federico Guerra <WOSS@guerra-tlc.com>
 */

/**
 * @file woss-helper.h
 * @brief Interface of the WossHelper class and of the WossSimTime attribute wrapper
 */

#ifdef NS3_WOSS_SUPPORT

#ifndef WOSS_HELPER_H
#define WOSS_HELPER_H


#include <string>
#include <map>
#include <memory>
#include <ssp-definitions.h>
#include <sediment-definitions.h>
#include <altimetry-definitions.h>
#include <pressure-definitions.h>
#include <time-arrival-definitions.h>
#include <transducer-definitions.h>
#include <transducer-handler.h>
#include <res-pressure-bin-db-creator.h>
#include <res-pressure-txt-db-creator.h>
#include <res-time-arr-bin-db-creator.h>
#include <res-time-arr-txt-db-creator.h>
#if defined (WOSS_NETCDF_SUPPORT)
#include <bathymetry-gebco-db-creator.h>
#include <sediment-deck41-db-creator.h>
#include <ssp-woa2005-db-creator.h>
#endif // defined (WOSS_NETCDF_SUPPORT)
#include <bellhop-creator.h>
#include <woss-manager-simple.h>
#include <woss-controller.h>

#include <ns3/woss-random-generator.h>
#include <ns3/woss-location.h>
#include <ns3/woss-time-reference.h>
#include <ns3/woss-prop-model.h>


#define WOSS_HELPER_ALL_COORDS(class ) woss::WossDbManager::CC ## class::DB_CDATA_ALL_OUTER_KEYS //!< WOSS custom container special db key valid for all geographic coordinates.
#define WOSS_HELPER_ALL_RANGES(class ) woss::WossDbManager::CC ## class::DB_CDATA_ALL_INNER_KEYS //!< WOSS custom container special db key valid for all ranges.
#define WOSS_HELPER_ALL_BEARINGS(class ) woss::WossDbManager::CC ## class::DB_CDATA_ALL_MEDIUM_KEYS //!< WOSS custom container special db key valid for all bearings.
#define WOSS_HELPER_ALL_TIMES(class ) woss::WossDbManager::CC ## class::DB_CDATA_ALL_TIME_KEYS //!< WOSS custom container special db key valid for all simulation times.


namespace ns3 {

/**
 * @ingroup woss
 *
 * wrapper class for the attribute system
 */
class WossSimTime : public woss::SimTime
{
};

/**
 * @ingroup woss
 *
 * @brief Helper class that configures the WOSS framework
 *
 * The WOSS custom databases (altimetry, bathymetry, sediment and SSP) allow the user to define the validity of the input value over complex polygons.
 * The geometry is based on:
 * 1) the coordinates [dec degrees] ==> they must be valid and they define a starting point on the earth surface
 * 2) the range [m] ==> the range define a positive distance from the generating coordinates
 * 3) the bearing [radians] ==> it defines the bearing of the resulting point/line
 * 4) the time value ==> defines its time validity for time evolution purposes.
 * Each and every key has a special value that extend the validity for all possible key values.
 *
 * Examples:
 * a) single point: 1) valid coordinates, 2) valid range, 3) valid bearing
 * b) whole surface: 1) special value, 2) special value, 3) special value
 * c) disc surface: 1) valid coordinates, 2) valid range, 3) special value
 * d) line: 1) valid coordinates, 2) special range, 3) valid value
 *
 * The user should try to quantize the geometry as much as possible. The WOSS framework will always approximate
 * to the closest coordinates available.
 *
 * Transducer related features (i.e. full transducer type and transducer max/min vertical angles) can be defined for:
 * 1) transmitter mobility model, nullptr means all transmitters
 * 2) receiver mobility model, nullptr means all receivers
 *
 * Examples:
 * a) single tx-rx pair: 1) valid transmitter mobility model, 2) valid transmitter mobility model
 * b) single tx-all rx: 1) valid transmitter mobility model, 2) nullptr receiver
 * c) all tx-rx pairs: 1) nullptr, 2) nullptr
 *
 */
class WossHelper : public Object
{

public:

  WossHelper (); //!< Default constructor.

  virtual ~WossHelper () = default; //!< Default destructor.

  /**
   * see .c file for info on attributes
   */
  static TypeId GetTypeId (void);

  /**
   * @param wossPropModel the WossPropModel instance. the WossHelper class will
   * automatically initialize all the needed connections.
   */
  void Initialize (Ptr<WossPropModel> wossPropModel);


  /**
   * Bounds a woss::CustomAngles object to a node pair (transmitter - receiver). A woss::CustomAngles defines the minimum
   * and maximum vertical angles to be used by the acoustic channel simulator
   * @param angles the woss::CustomAngles reference
   * @param tx the transmitter
   * @param rx the receiver
   * @return true if successful, false otherwise
   */
  bool SetAngles ( const woss::CustomAngles &angles, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Converts a std::string into a woss::CustomAngles object and bounds it to a node pair
   * @param angleString decimal degrees syntax = min|max
   * @param angles the woss::CustomAngles reference
   * @param tx the transmitter
   * @param rx the receiver
   * @return true if successful, false otherwise
   */
  bool SetAngles (const std::string &angleString, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Returns the woss::CustomAngles associated to the given transmitter and receiver pair.
   * @param tx the transmitter
   * @param rx the receiver
   * @return a valid woss::CustomAngles if the tx-rx pair is found, not valid object otherwise.
   */
  woss::CustomAngles GetAngles ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr ) const;

  /**
   * Erases the woss::CustomAngles associated to the given transmitter and receiver pair.
   * @param tx the transmitter
   * @param rx the receiver
   */
  void EraseAngles ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the minimum 3D receiver bearing angle [dec degrees] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * Exactly one of tx/rx may not be nullptr: the BellhopCreator 3D setters only
   * provide all-locations and (tx, rx) CoordZ overloads, so a single-sided call
   * is an error.
   * @param value minimum receiver bearing angle [dec degrees]
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetMinThetaRx3D ( double value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the minimum 3D receiver bearing angle [dec degrees] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseMinThetaRx3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the maximum 3D receiver bearing angle [dec degrees] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * Exactly one of tx/rx may not be nullptr: the BellhopCreator 3D setters only
   * provide all-locations and (tx, rx) CoordZ overloads, so a single-sided call
   * is an error.
   * @param value maximum receiver bearing angle [dec degrees]
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetMaxThetaRx3D ( double value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the maximum 3D receiver bearing angle [dec degrees] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseMaxThetaRx3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the total 3D receiver bearing angle steps for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * Exactly one of tx/rx may not be nullptr: the BellhopCreator 3D setters only
   * provide all-locations and (tx, rx) CoordZ overloads, so a single-sided call
   * is an error. A positive even value is rounded up to the next odd value.
   * @param value total receiver bearing angle steps (positive, odd)
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetThetaStepsRx3D ( int value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the total 3D receiver bearing angle steps for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseThetaStepsRx3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the minimum 3D transmitter take-off angle [dec degrees] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * Exactly one of tx/rx may not be nullptr: the BellhopCreator 3D setters only
   * provide all-locations and (tx, rx) CoordZ overloads, so a single-sided call
   * is an error.
   * @param value minimum transmitter take-off angle [dec degrees]
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetMinBetaTx3D ( double value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the minimum 3D transmitter take-off angle [dec degrees] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseMinBetaTx3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the maximum 3D transmitter take-off angle [dec degrees] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * Exactly one of tx/rx may not be nullptr: the BellhopCreator 3D setters only
   * provide all-locations and (tx, rx) CoordZ overloads, so a single-sided call
   * is an error.
   * @param value maximum transmitter take-off angle [dec degrees]
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetMaxBetaTx3D ( double value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the maximum 3D transmitter take-off angle [dec degrees] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseMaxBetaTx3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the total 3D transmitter take-off angle steps for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * Exactly one of tx/rx may not be nullptr: the BellhopCreator 3D setters only
   * provide all-locations and (tx, rx) CoordZ overloads, so a single-sided call
   * is an error. A positive even value is rounded up to the next odd value.
   * @param value total transmitter take-off angle steps (positive, odd)
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetBetaStepsTx3D ( int value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the total 3D transmitter take-off angle steps for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseBetaStepsTx3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the 3D box x extent [km] for all locations (tx == nullptr && rx ==
   * nullptr) or for the given transmitter/receiver pair. Exactly one of tx/rx
   * may not be nullptr: the BellhopCreator 3D setters only provide
   * all-locations and (tx, rx) CoordZ overloads, so a single-sided call is an
   * error. -1.0 means automatic (1.1 * tx-rx great circle distance).
   * @param value 3D box x extent [km], -1.0 = automatic
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetBoxX3D ( double value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the 3D box x extent [km] for all locations (tx == nullptr && rx ==
   * nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseBoxX3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the 3D box y extent [km] for all locations (tx == nullptr && rx ==
   * nullptr) or for the given transmitter/receiver pair. Exactly one of tx/rx
   * may not be nullptr: the BellhopCreator 3D setters only provide
   * all-locations and (tx, rx) CoordZ overloads, so a single-sided call is an
   * error. -1.0 means automatic (y range / 2).
   * @param value 3D box y extent [km], -1.0 = automatic
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetBoxY3D ( double value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the 3D box y extent [km] for all locations (tx == nullptr && rx ==
   * nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseBoxY3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the 3D environmental data grid y extent [m] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver
   * pair. Exactly one of tx/rx may not be nullptr: the BellhopCreator 3D
   * setters only provide all-locations and (tx, rx) CoordZ overloads, so a
   * single-sided call is an error. -1.0 means automatic (beam-spread driven).
   * @param value 3D environmental data grid y extent [m], -1.0 = automatic
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetYRange3D ( double value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the 3D environmental data grid y extent [m] for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseYRange3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Sets the 3D environmental data grid y number of steps for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver
   * pair. Exactly one of tx/rx may not be nullptr: the BellhopCreator 3D
   * setters only provide all-locations and (tx, rx) CoordZ overloads, so a
   * single-sided call is an error. A positive even value is rounded up to the
   * next odd value.
   * @param value 3D environmental data grid y number of steps (positive, odd)
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   * @return true on success, false if exactly one of tx/rx is non-null
   */
  bool SetYSteps3D ( int value, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Erases the 3D environmental data grid y number of steps for all locations
   * (tx == nullptr && rx == nullptr) or for the given transmitter/receiver pair.
   * @param tx transmitter mobility model (nullptr = all locations)
   * @param rx receiver mobility model (nullptr = all locations)
   */
  void EraseYSteps3D ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Imports a custom woss::Transducer (described by a file in in ASCII format) and bounds it to its type name.
   * A woss::Transducer allows the simulation of
   * a) transmitter and receiver power
   * b) Sound Pressure Level
   * c) vertical beam pattern
   * The type name is used by the WOSS framework as a lookup name
   * @param typeName transducer type name
   * @param fileName path to file
   * @return true if successful, false otherwise
   */
  bool ImportTransducerAscii (const std::string &typeName, const std::string &fileName);

  /**
   * Imports a custom woss::Transducer (described by a file in binary format) and bounds it to its type name.
   * @param typeName transducer type name
   * @param fileName path to file
   * @return true if successful, false otherwise
   */
  bool ImportTransducerBinary (const std::string &typeName, const std::string &fileName);

  /**
   * Bounds a woss::CustomTransducer to a node pair (transmitter - receiver)
   * @param type woss::CustomTransducer object
   * @param tx the transmitter
   * @param rx the receiver
   * @return true if successful, false otherwise
   */
  bool SetCustomTransducer ( const woss::CustomTransducer &type, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Converts a std::string into a woss::CustomTransducer and then bounds it to a node pair.
   * A CustomTransducer allows the user to define:
   * a) the woss::Transducer's type-name to be used
   * b) the beam pattern bearing orientation offset
   * c) the beam pattern vertical angle offset
   * d) the beam pattern horizontal angle offset
   * e) beam pattern value modifiers
   * @param transducerString type-name|bearing|vertical_rotation|horizontal_rotation|multiplier|additive
   * @param tx the transmitter
   * @param rx the receiver
   * @return true if successful, false otherwise
   */
  bool SetCustomTransducer ( const std::string &transducerString, Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Returns the woss::CustomTransducer associated to the given transmitter and receiver pair.
   * @param tx the transmitter
   * @param rx the receiver
   * @return a valid woss::CustomTransducer if the tx-rx pair is found, not valid object otherwise.
   */
  woss::CustomTransducer GetCustomTransducer ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr ) const;

  /**
   * Erases the woss::CustomTransducer associated to the given transmitter and receiver pair.
   * @param tx the transmitter
   * @param rx the receiver
   */
  void EraseCustomTransducer ( Ptr<MobilityModel> tx = nullptr, Ptr<MobilityModel> rx = nullptr );

  /**
   * Imports a custom woss::Altimetry and binds it to the designed space geometry.
   * A woss::Altimetry allows the user to simulate a custom sea surface wave function.
   * @see WossHelper for help on how to define a valid geometry
   * @param altimetry a pointer the input woss::Altimetry
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @return true if successful, false otherwise
   */
  bool SetCustomAltimetry ( const woss::Altimetry& altimetry, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Altimetry),
                            double bearing = WOSS_HELPER_ALL_BEARINGS (Altimetry),
                            double range = WOSS_HELPER_ALL_RANGES (Altimetry) );

  /**
   * Returns the woss::Altimetry associated to the given input geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @return a valid woss::Altimetry pointer if found, nullptr otherwise
   */
  std::unique_ptr<woss::Altimetry> GetCustomAltimetry ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Altimetry),
                                        double bearing = WOSS_HELPER_ALL_BEARINGS (Altimetry),
                                        double range = WOSS_HELPER_ALL_RANGES (Altimetry) );

  /**
   * Erases the woss::Altimetry associated to the given input geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   */
  void EraseCustomAltimetry ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Altimetry),
                              double bearing = WOSS_HELPER_ALL_BEARINGS (Altimetry),
                              double range = WOSS_HELPER_ALL_RANGES (Altimetry) );

  /**
   * Sets a custom altimetry value [m] (stored as a Bathymetry value) and binds
   * it to the designed space geometry.
   * @param altimetry the altimetry value [m]
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [dec degrees]
   * @param range the geometry range [m]
   * @return true on success
   */
  bool SetCustomAltimetryVal ( const woss::Bathymetry& altimetry, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (AltimetryVal),
                               double bearing = WOSS_HELPER_ALL_BEARINGS (AltimetryVal),
                               double range = WOSS_HELPER_ALL_RANGES (AltimetryVal) );

  /**
   * Reads the input string and stores each custom altimetry value [m].
   * Syntax: total_ranges|range_1[m]|alt_1[m]|...|range_final[m]|alt_final[m].
   * @param altimLine altimetry line in string format
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [dec degrees]
   * @return true on success
   */
  bool SetCustomAltimetryVal ( const std::string& altimLine, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (AltimetryVal),
                               double bearing = WOSS_HELPER_ALL_BEARINGS (AltimetryVal) );

  /**
   * Gets the custom altimetry value [m] stored at the given geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [dec degrees]
   * @param range the geometry range [m]
   * @return the stored value [m], or a default Bathymetry (0.0) when not found
   */
  woss::Bathymetry GetCustomAltimetryVal ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (AltimetryVal),
                               double bearing = WOSS_HELPER_ALL_BEARINGS (AltimetryVal),
                               double range = WOSS_HELPER_ALL_RANGES (AltimetryVal) );

  /**
   * Erases the custom altimetry value [m] associated to the given input geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [dec degrees]
   * @param range the geometry range [m]
   */
  void EraseCustomAltimetryVal ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (AltimetryVal),
                               double bearing = WOSS_HELPER_ALL_BEARINGS (AltimetryVal),
                               double range = WOSS_HELPER_ALL_RANGES (AltimetryVal) );

  /**
   * Imports custom altimetry values [m] from a text file with one
   * "range altimetry" pair per line, and binds them to the designed geometry.
   * @param altimetryFileName path to the input file
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [dec degrees]
   * @return true on success
   */
  bool ImportCustomAltimetry ( const std::string& altimetryFileName, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (AltimetryVal),
                               double bearing = WOSS_HELPER_ALL_BEARINGS (AltimetryVal) );

  /**
   * Imports custom woss::Sediment and binds it to the designed space geometry.
   * A woss::Sediment allows the user to simulate a sea bottom with custom acoustic parameters
   * @see WossHelper for help on how to define a valid geometry
   * @param req_type sediment layer to configure (bottom or top)
   */
  bool SetCustomSediment ( const woss::Sediment& sediment, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Sediment),
                           double bearing = WOSS_HELPER_ALL_BEARINGS (Sediment),
                           double range = WOSS_HELPER_ALL_RANGES (Sediment),
                           woss::SedimentReqType req_type = woss::SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );

  /**
   * Converts the input :std::string into a woss::Sediment object and binds it to the designed geometry.
   * @param sediment_string SSP in string format. syntax:
   *  - Sed_typename|SSP[m/s]|vel_c[m/s]|vel_s[m/s]|dens[g/cm^3]|att_c[db/wavelength]|att_s[db/wavelength]|bottom_depth[m]
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @param req_type sediment layer to configure (bottom or top)
   * @return true if successful, false otherwise
   */
  bool SetCustomSediment ( const std::string &sediment_string, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Sediment),
                           double bearing = WOSS_HELPER_ALL_BEARINGS (Sediment),
                           double range = WOSS_HELPER_ALL_RANGES (Sediment),
                           woss::SedimentReqType req_type = woss::SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );

  /**
   * Returns a pointer to the woss::Sediment associated to the given input geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @param req_type sediment layer to configure (bottom or top)
   * @return a valid woss::Sediment pointer if found, nullptr otherwise
   */
  std::unique_ptr<woss::Sediment> GetCustomSediment ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Sediment),
                                      double bearing = WOSS_HELPER_ALL_BEARINGS (Sediment),
                                      double range = WOSS_HELPER_ALL_RANGES (Sediment),
                                      woss::SedimentReqType req_type = woss::SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );

  /**
   * Erases the woss::Sediment associated to the given input geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @param req_type sediment layer to configure (bottom or top)
   */
  void EraseCustomSediment ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Sediment),
                             double bearing = WOSS_HELPER_ALL_BEARINGS (Sediment),
                             double range = WOSS_HELPER_ALL_RANGES (Sediment),
                             woss::SedimentReqType req_type = woss::SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );

  /**
   * Imports custom woss::SSP and binds it to the designed geometry and simulation time validity
   * A woss::SSP allows the user to simulate different sound speed functions which in turn impacts on the
   * acoustic propagation.
   * The @param time_value allows the user to simulate a woss::SSP with time evolution.
   * A SSP usually evolves during the day (day/night) and during the months (seasonal evolution)
   * @see WossHelper for help on how to define a valid geometry
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @param time_value the geometry time evolution step
   * @return true if successful, false otherwise
   */
  bool SetCustomSsp ( const woss::SSP& ssp, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (SSP),
                      double bearing = WOSS_HELPER_ALL_BEARINGS (SSP),
                      double range = WOSS_HELPER_ALL_RANGES (SSP),
                      const woss::Time& time_value = WOSS_HELPER_ALL_TIMES (SSP) );

  /**
   * Converts the input std::string into a custom woss::SSP object and assign it to the designed geometry
   * and simulation time validity.
   * @param sspString SSP in string format. syntax:
   *  - tot_values|depth_1[m]|SSP[m/s]|....|depth_final[m]|SSP_final[m/s]
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @param time_value the geometry time evolution step
   * @return true if successful, false otherwise
   */
  bool SetCustomSsp ( const std::string &sspString, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (SSP),
                      double bearing = WOSS_HELPER_ALL_BEARINGS (SSP),
                      double range = WOSS_HELPER_ALL_RANGES (SSP),
                      const woss::Time& time_value = WOSS_HELPER_ALL_TIMES (SSP) );

  /**
   * Reads the input file path and converts it to a woss::SSP and assign it to the input time-space geometry
   * @param sspFileName see WOSS manual for file syntax
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @param time_value the geometry time evolution step
   */
  bool ImportCustomSsp ( const std::string &sspFileName, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (SSP),
                         double bearing = WOSS_HELPER_ALL_BEARINGS (SSP),
                         const woss::Time& time_value = WOSS_HELPER_ALL_TIMES (SSP) );

  /**
   * Returns a pointer to the woss::SSP associated to the given input geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @param time_value the geometry time evolution step
   * @return a valid woss::SSP pointer if found, nullptr otherwise
   */
  std::unique_ptr<woss::SSP> GetCustomSsp ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (SSP),
                            double bearing = WOSS_HELPER_ALL_BEARINGS (SSP),
                            double range = WOSS_HELPER_ALL_RANGES (SSP),
                            const woss::Time& time_value = WOSS_HELPER_ALL_TIMES (SSP) );

  /**
   * Erases the woss::SSP associated to the given input geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @param time_value the geometry time evolution step
   */
  void EraseCustomSsp ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (SSP),
                        double bearing = WOSS_HELPER_ALL_BEARINGS (SSP),
                        double range = WOSS_HELPER_ALL_RANGES (SSP),
                        const woss::Time& time_value = WOSS_HELPER_ALL_TIMES (SSP) );

  /**
   * Imports custom woss::Bathymetry and binds it to the designed geometry
   * a woss::Bathymetry allows the user to design the geometry and the acoustic characteristics
   * of the sea bottom.
   * @see WossHelper for help on how to define a valid geometry
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @return true if successful, false otherwise
   */
  bool SetCustomBathymetry ( const woss::Bathymetry& bathymetry, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Bathymetry),
                             double bearing = WOSS_HELPER_ALL_BEARINGS (Bathymetry),
                             double range = WOSS_HELPER_ALL_RANGES (Bathymetry) );

  /**
   * reads the input std::string and converts it into a custom woss::Bathymetry object and binds it to
   * the input geometry
   * @param bathyLine bathymetry in string format. syntax:
   *  - tot_ranges|range_1[m]|dept_1[n]|....|range_final[m]|depth_final[m]
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @return true if successful, false otherwise
   */
  bool SetCustomBathymetry ( const std::string &bathyLine, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Bathymetry),
                             double bearing = WOSS_HELPER_ALL_BEARINGS (Bathymetry) );

  /**
   * Reads the given file and converts it to a custom woss::Bathymetry object, binded to the given
   * geometry
   * @param bathyFile see WOSS manual for file syntax
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @return true if successful, false otherwise
   */
  bool ImportCustomBathymetry ( const std::string &bathyFile, const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Bathymetry),
                                double bearing = WOSS_HELPER_ALL_BEARINGS (Bathymetry) );

  /**
   * Returns the woss::Bathymetry stored at the given input geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   * @return the stored woss::Bathymetry value [m]; HUGE_VAL when the geometry
   * was not found (WossDbManager miss sentinel)
   */
  woss::Bathymetry GetCustomBathymetry ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Bathymetry),
                                          double bearing = WOSS_HELPER_ALL_BEARINGS (Bathymetry),
                                          double range = WOSS_HELPER_ALL_RANGES (Bathymetry) );

  /**
   * Erases the woss::Bathymetry associated to the given input geometry.
   * @param txCoord the geometry originating geographical coordinates
   * @param bearing the geometry bearing [radians]
   * @param range the geometry range
   */
  void EraseCustomBathymetry ( const woss::Coord& txCoord = WOSS_HELPER_ALL_COORDS (Bathymetry),
                               double bearing = WOSS_HELPER_ALL_BEARINGS (Bathymetry),
                               double range = WOSS_HELPER_ALL_RANGES (Bathymetry) );


protected:
  virtual void DoDispose (void); //!< action to be performed during de-initialization

  virtual void DoInitialize (void); //!< action to be performed during initialization

private:
  void CheckInitialized (void) const; //!< Checks if Helper is correctly initialized

  typedef std::map< MobilityModel*, std::shared_ptr<WossLocation> > MobLocMap;  //!< std::map that associates a ns3::MobilityModel pointer to a ns3::WossLocation pointer.
  typedef MobLocMap::iterator MLMIter; //!< iterator typedef
  typedef MobLocMap::const_iterator MLMCIter; //!< constant iterator typedef
  typedef MobLocMap::reverse_iterator MLMRIter; //!< reverse iterator typedef
  typedef MobLocMap::const_reverse_iterator MLMCRIter; //!< constant reverse iterator typedef

  /**
   * Converts a input ns3::Ptr<MobilityModel> to a naked ns3::WossLocation pointer, in order to manage the current node position within the WOSS framework.
   * @param ptr a ns3::Ptr to a ns3::MobilityModel
   * @return a valid std::shared_pointer to a ns3::WossLocation
   */
  std::shared_ptr<WossLocation> GetWossLocation ( Ptr<MobilityModel> ptr );

  /**
   * Creates a directory with the input path. The user must have proper authorization
   *
   * @param path the directory path
   * @return true if successful, false otherwise
   */
  bool CreateDirectory (const std::string& path);

  MobLocMap m_locMap; //!< map of all simulated nodes

  std::unique_ptr<woss::SSP> m_sspProto; //!< woss::SSP prototype which will be plugged into the WOSS framework.
  std::unique_ptr<woss::Sediment> m_sedimentProto; //!< woss::Sediment prototype which will be plugged into the WOSS framework.
  std::unique_ptr<woss::Pressure> m_pressureProto; //!< woss::Pressure prototype which will be plugged into the WOSS framework.
  std::unique_ptr<woss::TimeArr> m_timeArrProto; //!< woss::TimeArr prototype which will be plugged into the WOSS framework.
  std::unique_ptr<woss::Transducer> m_transducerProto; //!< woss::Transducer prototype which will be plugged into the WOSS framework.
  std::unique_ptr<woss::Altimetry> m_altimetryProto; //!< woss::Altimetry prototype which will be plugged into the WOSS framework.
  std::unique_ptr<woss::Location> m_locationProto; //!< woss::Location prototype which will be plugged into the WOSS framework.
  int64_t m_wossRandomGenStream; //!< random generator used by the WOSS framework.
  std::unique_ptr<WossRandomGenerator> m_randomGenProto; //!< woss::RandomGenerator prototype which will be plugged into the WOSS framework.
  std::unique_ptr<WossTimeReference> m_timeRefProto; //!< woss::TimeReference prototype which will be plugged into the WOSS framework.

  woss::DefHandler& m_defHandler; //!< Definition Handler object allocated by the helper.

  bool m_resDbCreatorDebug; //!< enable/disable the debug prints of the woss results database creator.
  bool m_resDbDebug; //!< enable/disable the debug prints of the woss result databases.
  bool m_resDbUseBinary; //!< set up the woss result database format: binary or textual.
  bool m_resDbUseTimeArr; //!< set up the woss result databases data format: power delay profile or single pressure tap.
  double m_resDbSpaceSampling; //!< set up the woss result database 2D spatial sampling
  std::string m_resDbFilePath; //!< set up the woss result database file path
  std::string m_resDbFileName; //!< set up the woss result database file name (without path)
  std::shared_ptr<woss::ResPressureBinDbCreator> m_resDbCreatorPressBin; //!< the helper will automatically allocate the desired result database creator based on current configuration.
  std::shared_ptr<woss::ResPressureTxtDbCreator> m_resDbCreatorPressTxt; //!< the helper will automatically allocate the desired result database creator based on current configuration.
  std::shared_ptr<woss::ResTimeArrBinDbCreator> m_resDbCreatorTimeArrBin; //!< the helper will automatically allocate the desired result database creator based on current configuration.
  std::shared_ptr<woss::ResTimeArrTxtDbCreator> m_resDbCreatorTimeArrTxt; //!< the helper will automatically allocate the desired result database creator based on current configuration.

#if defined (WOSS_NETCDF_SUPPORT)
  bool m_sedimDbCreatorDebug; //!< enable/disable the debug prints of the woss sediment database creator.
  bool m_sedimDbDebug; //!< enable/disable the debug prints of the woss sediment database.
#if defined (WOSS_NETCDF4_SUPPORT)
  int m_sedimDbDeck41DbType; //!< set the DECK41 database data format type. 0 = V1 data format, 1 = V2 data format
#endif // defined (WOSS_NETCDF4_SUPPORT)
  std::string m_sedimDbCoordFilePath; //!< setup the path of the sediment database indexed by geographical coordinates with decimal degrees resolution
  std::string m_sedimDbMarsdenFilePath; //!< setup the path of the sediment database indexed by geographical coordinates with marsden square resolution
  std::string m_sedimDbMarsdenOneFilePath; //!< setup the path of the sediment database indexed by geographical coordinates with marsden one square resolution
  std::shared_ptr<woss::SedimDeck41DbCreator> m_sedimDbCreator; //!< the helper will automatically allocate the woss sediment database creator

  bool m_sspDbCreatorDebug; //!< enable/disable the debug prints of the woss SSP database creator.
  bool m_sspDbDebug; //!< enable/disable the debug prints of the woss SSP database.
  std::string m_sspDbFilePath; //!< setup the path of the woss monthly SSP database indexed by geographical coordinates
#if defined (WOSS_NETCDF4_SUPPORT)
  int m_sspWoaDbType; //!< WOA SSP Db Type: 0 = 2005 format Db, 1 2013 Format Db
#endif // defined (WOSS_NETCDF_SUPPORT)
  std::shared_ptr<woss::SspWoa2005DbCreator> m_sspDbCreator; //!< the helper will automatically allocate the woss sediment database creator

  bool m_bathyDbCreatorDebug; //!< enable/disable the debug prints of the woss Bathymetry database creator.
  bool m_bathyDbDebug; //!< enable/disable the debug prints of the woss Bathymetry database (GEBCO).
  int m_bathyDbGebcoFormat; //!< setup the the GEBCO database format: 0=1D one minute, 1=1D 30 seconds, 2=2D one minute, 3=2D 30 seconds, 4=2D 15 seconds
  std::string m_bathyDbFilePath; //!< setup the path of the woss GEBCO database
  std::shared_ptr<woss::BathyGebcoDbCreator> m_bathyDbCreator; //!< the helper will automatically allocate the woss GEBCO bathymetry db creator
#endif // defined (WOSS_NETCDF_SUPPORT)

  bool m_wossDbManagerDebug; //!< enable/disable the debug prints of the woss DB manager object.

  std::shared_ptr<woss::WossDbManager> m_wossDbManager; //!< the helper will automatically allocate the woss DB manager

  bool m_wossCreatorDebug; //!< enable/disable the debug prints of the woss creator.
  bool m_wossDebug; //!< enable/disable the debug prints of all woss objects
  bool m_wossClearWorkDir; //!< woss object configuration: clear the temporary files created by the underlying channel simulator
  double m_evolutionTimeQuantum;  //!< woss object configuration: evolution time quantum
  int m_totalRuns;  //!< woss object configuration: total number of channel simulator runs
  double m_frequencyStep;  //!< woss object configuration: number of frequency steps
  int m_totalRangeSteps;  //!< woss object configuration: tx - rx range sampling steps
  double m_txMinDepthOffset;  //!< woss object configuration: transmitter min offset in meters
  double m_txMaxDepthOffset;  //!< woss object configuration: transmitter max offset in meters
  int m_totalTransmitters;  //!< woss object configuration: total number of transmitting sources
  int m_totalRxDepths;  //!< woss object configuration: receiver depth sampling
  double m_rxMinDepthOffset;  //!< woss object configuration: receiver min depth offset in meters
  double m_rxMaxDepthOffset;  //!< woss object configuration: receiver max depth offset in meters
  int m_totalRxRanges;  //!< woss object configuration: receiver range sampling
  double m_rxMinRangeOffset;  //!< woss object configuration: receiver min range offset in meters
  double m_rxMaxRangeOffset;  //!< woss object configuration: receiver max range offset in meters
  int m_totalRays;  //!< woss object configuration: total number of rays (0 = automatic)
  double m_minAngle;  //!< woss object configuration: minimum vertical angle in decimal degrees
  double m_maxAngle;  //!< woss object configuration: maximum vertical angle in decimal degrees
  double m_sspDepthPrecision;  //!< woss object configuration: SSP depth precision in meters
  int m_normalizedSspDepthSteps;  //!< woss object configuration: SSP depth quantization steps
  std::string m_workDirPath;  //!< woss object configuration: path of the temporary directory
  std::string m_bellhopPath;  //!< woss object configuration: path of the Bellhop executable
  std::string m_bellhopBinName;  //!< woss object configuration: Bellhop binary name
  std::string m_bellhopMode;  //!< woss object configuration: Bellhop mode string
  std::string m_bellhopBeamOptions;  //!< woss object configuration: Bellhop beam option string
  std::string m_bellhopBathyType;  //!< woss object configuration: Bellhop bathymetry type string
  std::string m_bathyMethod; //!< woss object configuration: Bathymetry write method string
  std::string m_bellhopAltimType;  //!< woss object configuration: Bellhop Altimetry type string
  int m_bellhopArrSyntax; //!< woss object configration: Bellhop Arr file syntax to be used during .arr file parsing, range [0,2]
  int m_bellhopShdSyntax; //!< woss object configration: Bellhop Shd file syntax to be used during .shd file parsing, range [0,1]
  int m_bellhopModel; //!< woss object configration: Bellhop model to be used (0 = BELLHOP_2D, 1 = BELLHOP_3D, 2 = BELLHOP_N2D)
  double m_minThetaRx3D; //!< woss object configration: minimum 3D receiver bearing angle [dec degrees]
  double m_maxThetaRx3D; //!< woss object configration: maximum 3D receiver bearing angle [dec degrees]
  int m_thetaStepsRx3D; //!< woss object configration: total 3D receiver bearing angle steps (positive, odd)
  double m_minBetaTx3D; //!< woss object configration: minimum 3D transmitter take-off angle [dec degrees]
  double m_maxBetaTx3D; //!< woss object configration: maximum 3D transmitter take-off angle [dec degrees]
  int m_betaStepsTx3D; //!< woss object configration: total 3D transmitter take-off angle steps (positive, odd)
  double m_boxX3D; //!< woss object configration: 3D box x extent [km], -1.0 = automatic (1.1 * tx-rx great circle distance)
  double m_boxY3D; //!< woss object configration: 3D box y extent [km], -1.0 = automatic (y range / 2)
  double m_yRange3D; //!< woss object configration: 3D environmental data grid y extent [m], -1.0 = automatic
  int m_ySteps3D; //!< woss object configration: 3D environmental data grid y number of steps (positive, odd)
  double m_txMinXOffset; //!< woss object configration: minimum tx x offset [m]
  double m_txMinYOffset; //!< woss object configration: minimum tx y offset [m]
  double m_txMaxXOffset; //!< woss object configration: maximum tx x offset [m]
  double m_txMaxYOffset; //!< woss object configration: maximum tx y offset [m]
  WossSimTime m_simTime;  //!< woss object configuration: woss simulation times (start and end sim times)
  std::shared_ptr<woss::BellhopCreator> m_bellhopCreator; //!< the helper will automatically allocate the woss creator
  double m_boxDepth; //!< woss object configuration: maximum depth to trace rays to; deeper rays will be ignored
  double m_boxRange; //!< woss object configuration: maximum range to trace rats to; longer rays will be ignored

  bool m_wossManagerDebug; //!< enable/disable the debug prints of the woss manager.
  bool m_isTimeEvolutionActive; //!< enable/disable the time evolution feature.
  bool m_isTimeArrAvg; //!< enable/disable the receiver-window averaging of WossManager TimeArr queries.
  bool m_isPressureAvg; //!< enable/disable the receiver-window averaging of WossManager Pressure queries.
  int m_concurrentThreads; //!< number of concurrent threads (0 = auto).
  double m_wossManagerSpaceSampling; //!< woss manager space sampling in meters
  bool m_wossManagerUseMultiThread; //!< enable/disable the multithread feature
  bool m_wossManagerUseThreadPool; //!< enable/disable multithread's thread pool feature
  std::shared_ptr<woss::WossManagerSimple<woss::WossManagerResDb> > m_wossManagerSimple; //!<  the helper will automatically allocate the desired woss manager based on current configuration.
  std::shared_ptr<woss::WossManagerSimple<woss::WossManagerResDbMT> > m_wossManagerMulti; //!<  the helper will automatically allocate the desired woss manaeger based on current configuration.

  bool m_wossTransducerHndlDebug; //!< enable/disable the debug prints of the woss transducer handler.
  std::shared_ptr<woss::TransducerHandler> m_wossTransducerHndl; //!< the helper will automatically allocate the woss Transducer handler.

  bool m_wossControllerDebug; //!< enable/disable the debug prints of the woss conteroller
  std::shared_ptr<woss::WossController> m_wossController; //!< the helper will automatically allocate the woss controller.

  bool m_initialized; //!< initialization complete flag.
};

/**
 * syntax: start_day|start_month|start_year|start_hour|start_minutes|start_seconds|end_day|end_month|end_year|end_hours|end_minutes|end_seconds
 * @param os ostream
 * @param simTime WossSimTime
 * @return ostream
 */
std::ostream &operator << (std::ostream &os, const WossSimTime &simTime);
std::istream &operator >> (std::istream &is, WossSimTime &simeTime);

/**
 * Helper function that creates a Vector cartesian coordinates in WGS84 format converted from geographic coordinates
 * @param latitude latitude in decimal degrees
 * @param longitude longitude in decimal degrees
 * \maram depth depth in meters
 * @return a ns3::Vector
 */
Vector CreateVectorFromCoords (double latitude, double longitude, double depth);

/**
 * Helper function that creates a Vector cartesian coordinates in WGS84 format converted from geographic coordinates
 * @param coordz woss::CoordZ object
 * @return a ns3::Vector
 */
Vector CreateVectorFromCoordZ (const woss::CoordZ &coordz);

/**
 * Helper function that creates a CoordZ converted from cartesian coordinates in WGS84 format
 * @param vect a valid ns3::Vector
 * @return a woss::CoordZ
 */
woss::CoordZ CreateCoordZFromVector (Vector vect);

/**
 * Helper function that creates a Coord object converted from cartesian coordinates in WGS84 format
 * @param vect a valid ns3::Vector
 * @return a woss::Coord
 */
woss::Coord CreateCoordFromVector (Vector vect);


ATTRIBUTE_HELPER_HEADER (WossSimTime);

}

#endif /* WOSS_HELPER_H */

#endif /* NS3_WOSS_SUPPORT */

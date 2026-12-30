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
 * @file woss-aloha-example.cc
 * @brief Implementation of the WOSS aloha example
 * @ingroup woss
 */

#ifndef NS3_WOSS_SUPPORT
int
main (int argc, char *argv[])
{
  return 0;
}
#else

#include "woss-aloha-example.h"
#include "ns3/woss-channel.h"
#include "ns3/woss-waypoint-mobility-model.h"
#include "ns3/woss-position-allocator.h"
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/applications-module.h"
#include "ns3/mobility-module.h"
#include "ns3/log.h"
#include "ns3/config.h"
#include "ns3/callback.h"
#include "ns3/stats-module.h"


#include <fstream>
#include <sstream>
#include <cmath>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("WossAlohaExample");


Experiment::Experiment ()
  :   m_posAllocSelector (0),
    m_totalRate (4096),
    m_maxRange (3000),
    m_numNodes (2),
    m_pktSize (1000),
    m_simTime (Seconds (5000)),
    m_databasePath (""),
    m_useMultithread (true),
    m_useThreadPool (true),
    m_useTimeEvolution (false),
    m_bellhopModel (1),
    m_bytesTotal (0),
    m_dataMode ()
{
  //m_databasePath = "/home/fedwar/ns/ocean_databases/dbs";
}

void
Experiment::InitWossHelper (Ptr<WossHelper> wossHelper, Ptr<WossPropModel> wossProp, woss::CoordZ &txCoordZ)
{
  wossHelper->SetAttribute ("ResDbUseBinary", BooleanValue (false));
  wossHelper->SetAttribute ("ResDbUseTimeArr", BooleanValue (true));
  wossHelper->SetAttribute ("ResDbFilePath", StringValue ("./woss-aloha-example-output/res-db/"));
  wossHelper->SetAttribute ("ResDbFileName", StringValue ("woss-aloha-example-results.dat"));

  if (m_databasePath != "")
    {
#if defined (WOSS_NETCDF_SUPPORT)
      wossHelper->SetAttribute ("SedimDbCoordFilePath", StringValue (m_databasePath + "/seafloor_sediment/DECK41_V2_coordinates.nc"));
      wossHelper->SetAttribute ("SedimDbMarsdenFilePath", StringValue (m_databasePath + "/seafloor_sediment/DECK41_V2_marsden_square.nc"));
      wossHelper->SetAttribute ("SedimDbMarsdenOneFilePath", StringValue (m_databasePath + "/seafloor_sediment/DECK41_V2_marsden_one_degree.nc"));
      wossHelper->SetAttribute ("BathyDbDebug", BooleanValue (false));
#if defined (WOSS_NETCDF4_SUPPORT)
      wossHelper->SetAttribute ("BathyDbGebcoFormat", IntegerValue (4)); // 15 seconds, 2D netcdf format
      wossHelper->SetAttribute ("BathyDbCoordFilePath", StringValue (m_databasePath + "/bathymetry/GEBCO_2026_sub_ice.nc"));
      wossHelper->SetAttribute ("SspDbWoaDbType", IntegerValue (1)); // 2013 WOA DB Format
      wossHelper->SetAttribute ("SspDbCoordFilePath", StringValue (m_databasePath + "/ssp/WOA2023/WOA2023_SSP_April.nc"));
      wossHelper->SetAttribute ("SedimentDbDeck41DbType", IntegerValue (1)); // DECK41 V2 database data format
#else
      wossHelper->SetAttribute ("BathyDbGebcoFormat", IntegerValue (3)); // 30 seconds, 2D netcdf format
      wossHelper->SetAttribute ("BathyDbCoordFilePath", StringValue (m_databasePath + "/bathymetry/GEBCO_2014_2D.nc"));
      wossHelper->SetAttribute ("SspDbCoordFilePath", StringValue (m_databasePath + "/ssp/WOA2009/2WOA2009_SSP_April.nc"));
#endif // defined (WOSS_NETCDF4_SUPPORT)
#endif // defined (WOSS_NETCDF_SUPPORT)
    }
  wossHelper->SetAttribute ("WossCleanWorkDir", BooleanValue (false));
  // In 3D mode (WossBellhopModel = 1 or 2) WOSS overrides this binary name internally with
  // bellhop3d.exe, whose directory (/opt/ns/at/at_extracted/bin) must be on PATH.
  wossHelper->SetAttribute ("WossBellhopBinName", StringValue ("bellhop.exe"));
  wossHelper->SetAttribute ("WossWorkDirPath", StringValue ("./woss-aloha-example-output/work-dir/"));
  wossHelper->SetAttribute ("WossManagerTotalThreads", IntegerValue (0));
  wossHelper->SetAttribute ("WossManagerUseMultithread", BooleanValue (m_useMultithread));
  wossHelper->SetAttribute ("WossManagerUseThreadPool", BooleanValue (m_useThreadPool));
  // Receiver-window averaging flags: false = point extraction at the queried rx depth/range.
  // true for window-averaged queries.
  wossHelper->SetAttribute ("WossManagerTimeArrAvg", BooleanValue (true));
  wossHelper->SetAttribute ("WossManagerPressureAvg", BooleanValue (true));
  wossHelper->SetAttribute ("WossSimTime", StringValue ("1|10|2012|0|1|1|1|10|2012|0|1|1"));
  wossHelper->SetAttribute ("WossTotalRuns", IntegerValue(1));
  wossHelper->SetAttribute ("WossTotalRangeSteps", IntegerValue (100));
  wossHelper->SetAttribute ("WossTxMinDepthOffset", DoubleValue (-0.1));
  wossHelper->SetAttribute ("WossTxMaxDepthOffset", DoubleValue (0.1));
  wossHelper->SetAttribute ("WossTotalTransmitters", IntegerValue(1));
  wossHelper->SetAttribute ("WossTotalRxDepths", IntegerValue(2));
  wossHelper->SetAttribute ("WossRxMinDepthOffset",  DoubleValue (-0.1));
  wossHelper->SetAttribute ("WossRxMaxDepthOffset",  DoubleValue (0.1));
  wossHelper->SetAttribute ("WossTotalRxRanges", IntegerValue(2));
  wossHelper->SetAttribute ("WossRxMinRangeOffset", DoubleValue (-0.1));
  wossHelper->SetAttribute ("WossRxMaxRangeOffset", DoubleValue (0.1));
  wossHelper->SetAttribute ("WossTotalRays", IntegerValue(1000)); // use 0 for a longer and a most thorough sim
  wossHelper->SetAttribute ("WossMinAngle", DoubleValue(-45.0));
  wossHelper->SetAttribute ("WossMaxAngle", DoubleValue(45.0));
  wossHelper->SetAttribute ("WossBellhopModel", IntegerValue (m_bellhopModel));
  wossHelper->SetAttribute ("WossMinThetaRx3D", DoubleValue (-10.0));
  wossHelper->SetAttribute ("WossMaxThetaRx3D", DoubleValue (10.0));
  wossHelper->SetAttribute ("WossThetaStepsRx3D", IntegerValue (3));
  wossHelper->SetAttribute ("WossMinBetaTx3D", DoubleValue (-10.0));
  wossHelper->SetAttribute ("WossMaxBetaTx3D", DoubleValue (10.0));
  wossHelper->SetAttribute ("WossBetaStepsTx3D", IntegerValue (3));
  wossHelper->SetAttribute ("WossBoxX3D", DoubleValue (-1.0));
  wossHelper->SetAttribute ("WossBoxY3D", DoubleValue (-1.0));
  wossHelper->SetAttribute ("WossYRange3D", DoubleValue (-1.0));
  wossHelper->SetAttribute ("WossYSteps3D", IntegerValue (15));
  wossHelper->SetAttribute ("WossBellhopArrSyntax", IntegerValue (2)); // Check woss::BellhopArrSyntax; 2 means bellhop output syntax >= march 2019
  wossHelper->SetAttribute ("WossBellhopShdSyntax", IntegerValue (1));
  wossHelper->SetAttribute ("WossManagerTimeEvoActive", BooleanValue (m_useTimeEvolution));


  // The remaining Bellhop writer parameters required by the pipeline: in 3D
  // mode the bathymetry method must be 'R' or 'C' and the altimetry type first
  // char must be 'R' or 'C'; in 2D mode the bathymetry write method is 'D' and
  // the altimetry type is 'LL' (linear grid, LONG format: the per-range top
  // sediments set below are written into the .ati file).
  // This example can run in both modes through the BellhopModel
  // command-line parameter, so the two mode-dependent codes are selected here.
  const bool is3D = (m_bellhopModel != 0);
  wossHelper->SetAttribute ("WossBellhopMode", StringValue ("A"));
  wossHelper->SetAttribute ("WossBellhopBathyType", StringValue ("LL"));
  wossHelper->SetAttribute ("WossBathyWriteMethod", StringValue (is3D ? "R" : "D"));
  wossHelper->SetAttribute ("WossBellhopAltimType", StringValue (is3D ? "RL" : "LL"));

  wossHelper->Initialize (wossProp);

  if (m_databasePath == "")
    {
      // ---- Cave scenario: full logic of the WOSS cave scenario
      // (src/woss/tests/woss-bellhop-test.cpp doInit()). A single cave-centred,
      // circle-symmetric world map keyed at the reference coordinate txCoordZ
      // (the cave origin, exactly like woss-bellhop-test.cpp keys every
      // setCustom* call at tx_coordz) with the all-bearings sentinel (-190.0),
      // so the same data is valid in 2D and 3D mode:
      //  - bathymetry: radial line depth = bathyValue (|r|)
      //  - altimetry (ceiling): radial line altitude = ceilingValue (|r|)
      //  - SSP: the inside-cave profile is stored as a range line over
      //    [0, cave_radius], the outside-cave profile at
      //    cave_radius + 0.25 * (m_maxRange - cave_radius)
      //  - sediment: per range, inside the cave the bottom AND the top layers
      //    are HARD_BOTTOM, outside they are CLAY (bottom) and AIR (top)
      const double all_bearings = -190.0; // woss::WossDbManager::CCBathymetry::DB_CDATA_ALL_MEDIUM_KEYS
      const int n_steps = 61;
      const double max_req = 3000.0;           // map half-extent [m]
      const double cave_radius = 450.0;        // rim radius [m] (cave entrance)
      const double rim_shelf_width = 5.0;      // flat rim extent [m]
      const double open_start_depth = 300.0;   // at |r| = max_req [m]
      const double open_end_depth = 50.0;      // at |r| = cave_radius [m]
      const double floor_center_depth = 100.0; // at r = 0 [m]
      // Cave ceiling (altitude [m]; 0.0 = sea surface) — woss-bellhop-test values.
      const double ceiling_rim_depth = 10.0;   // at |r| = cave_radius [m]
      const double ceiling_center_depth = 7.5; // at r = 0 [m]
      // SSP placement — woss-bellhop-test values, D = the example maximum range.
      const double ssp_inside_range = 0.0;
      const double ssp_outside_range = cave_radius
                                      + 0.25 * (static_cast<double> (m_maxRange) - cave_radius);
      const int ssp_inside_samples = 4;
      const std::string ssp_inside_string = "19|0.0|1515.00|5.0|1508.00|10.0|1498.00|15.0|1489.00|"
                                            "20.0|1484.00|30.0|1481.00|50.0|1479.80|75.0|1480.20|"
                                            "100.0|1480.60|150.0|1481.40|200.0|1482.20|250.0|1483.00|"
                                            "300.0|1483.80|400.0|1485.40|500.0|1487.00|600.0|1488.60|"
                                            "700.0|1490.20|850.0|1492.60|1000.0|1495.00";
      const std::string ssp_outside_string = "19|0.0|1525.00|5.0|1527.50|10.0|1528.00|15.0|1525.00|"
                                             "20.0|1518.00|30.0|1505.00|50.0|1492.00|75.0|1486.00|"
                                             "100.0|1483.00|150.0|1481.00|200.0|1480.00|250.0|1479.50|"
                                             "300.0|1479.50|400.0|1481.10|500.0|1482.70|600.0|1484.30|"
                                             "700.0|1485.90|850.0|1488.30|1000.0|1490.70";

      // Radial profile helpers (pure functions of a = |r|, a in [0, max_req]).
      auto bathyValue = [&] (double a) -> double
        {
          if (a >= max_req)
            {
              return open_start_depth;
            }
          if (a >= cave_radius)
            {
              return open_end_depth + (open_start_depth - open_end_depth)
                     * (a - cave_radius) / (max_req - cave_radius);
            }
          if (a >= cave_radius - rim_shelf_width)
            {
              return open_end_depth; // rim shelf, flat
            }
          return open_end_depth + (floor_center_depth - open_end_depth)
                 * ((cave_radius - rim_shelf_width - a) / (cave_radius - rim_shelf_width));
        };

      auto ceilingValue = [&] (double a) -> double
        {
          if (a >= max_req)
            {
              return 0.0;
            }
          if (a >= cave_radius)
            {
              return ceiling_rim_depth + (0.0 - ceiling_rim_depth)
                     * (a - cave_radius) / (max_req - cave_radius);
            }
          if (a >= cave_radius - rim_shelf_width)
            {
              return ceiling_rim_depth; // flat
            }
          return ceiling_rim_depth + (ceiling_center_depth - ceiling_rim_depth)
                 * ((cave_radius - rim_shelf_width - a) / (cave_radius - rim_shelf_width));
        };

      // Single radial bathymetry line (depth >= 0) at all-coordinates / all-bearings.
      std::ostringstream bathyOss;
      bathyOss << (n_steps + 1);
      for (int i = 0; i <= n_steps; ++i)
        {
          double r = -max_req + (2.0 * max_req / n_steps) * i;
          bathyOss << "|" << r << "|" << bathyValue (std::fabs (r));
        }
      wossHelper->SetCustomBathymetry (bathyOss.str (), txCoordZ, all_bearings);
      // Single value-based radial altimetry (ceiling) line at the same keys.
      std::ostringstream altimOss;
      altimOss << (n_steps + 1);
      for (int i = 0; i <= n_steps; ++i)
        {
          double r = -max_req + (2.0 * max_req / n_steps) * i;
          altimOss << "|" << r << "|" << ceilingValue (std::fabs (r));
        }
      wossHelper->SetCustomAltimetryVal (altimOss.str (), txCoordZ, all_bearings);

      // Inside-cave SSP stored as a range line over [ssp_inside_range, cave_radius]
      // so that the nearest-range selection boundary sits at
      // midpoint(cave_radius, ssp_outside_range) and the cave interior is fully
      // covered by the inside profile.
      for (int i = 0; i < ssp_inside_samples; ++i)
        {
          double r = ssp_inside_range
                     + (cave_radius - ssp_inside_range) * i / (ssp_inside_samples - 1);
          wossHelper->SetCustomSsp (ssp_inside_string, txCoordZ, all_bearings, r);
        }
      // Outside-cave SSP, a quarter of the way from the rim to the maximum range.
      wossHelper->SetCustomSsp (ssp_outside_string, txCoordZ, all_bearings, ssp_outside_range);

      // Per-range radial sediment, both layers: hard bottom inside the cave,
      // clay bottom + air top outside the cave.
      for (int i = 0; i <= n_steps; ++i)
        {
          double r = -max_req + (2.0 * max_req / n_steps) * i;
          if (std::fabs (r) <= cave_radius)
            {
              wossHelper->SetCustomSediment (woss::SedimentHardBottom (), txCoordZ,
                                             all_bearings, r, woss::SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM);
              wossHelper->SetCustomSediment (woss::SedimentHardBottom (), txCoordZ,
                                             all_bearings, r, woss::SedimentReqType::SEDIMENT_REQ_TYPE_TOP);
            }
          else
            {
              wossHelper->SetCustomSediment (woss::SedimentClay (), txCoordZ,
                                             all_bearings, r, woss::SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM);
              wossHelper->SetCustomSediment (woss::SedimentAir (), txCoordZ,
                                             all_bearings, r, woss::SedimentReqType::SEDIMENT_REQ_TYPE_TOP);
            }
        }
    }

}

void
Experiment::ReceivePacket (Ptr<Socket> socket)
{
  Ptr<Packet> packet;
  while ((packet = socket->Recv ()))
    {
      NS_LOG_DEBUG ("Received a packet of size " << packet->GetSize () << " bytes");
      m_bytesTotal += packet->GetSize ();
    }
}



uint32_t
Experiment::Run (uint32_t param)
{
  UanHelper uan;


  uint32_t depth = 70;
  double sinkLatitude = 42.59;
  double sinkLongitude = 10.125;

  woss::CoordZ sinkCoord = woss::CoordZ (sinkLatitude, sinkLongitude, depth);

  m_bytesTotal = 0;

  uint32_t nNodes = param;

  Ptr<WossHelper> wossHelper = CreateObject<WossHelper> ();

//   Ptr<UanPhyCalcSinrFhFsk> sinr = CreateObject<UanPhyCalcSinrFhFsk> ();
  Ptr<UanPhyCalcSinrDefault> sinr = CreateObject<UanPhyCalcSinrDefault> ();

  UanTxMode mode;
//   mode = UanTxModeFactory::CreateMode (UanTxMode::FSK, 80, 80, 22000, 4000, 13, "FSK");
  mode = UanTxModeFactory::CreateMode (UanTxMode::PSK, 200, 200, 22000, 4000, 4, "QPSK");

  UanModesList myModes;
  myModes.AppendMode (mode);

  uan.SetPhy ("ns3::UanPhyGen",
              "SinrModel", PointerValue (sinr),
              "SupportedModes", UanModesListValue (myModes));

  uan.SetMac ("ns3::UanMacAloha");

  Ptr<WossPropModel> wossProp = CreateObjectWithAttributes<WossPropModel> ();
  InitWossHelper (wossHelper, wossProp, sinkCoord);

  Ptr<WossChannel> wossChannel = CreateObjectWithAttributes<WossChannel> ("PropagationModel", PointerValue (wossProp));
  wossChannel->SetAttribute ("ChannelEqSnrThresholdDb", DoubleValue (-100.0));

  NodeContainer sink;
  sink.Create (1);
  NetDeviceContainer sinkDev = uan.Install (sink, wossChannel);

  NodeContainer nodes;
  nodes.Create (nNodes);
  NetDeviceContainer devices = uan.Install (nodes, wossChannel);

  MobilityHelper mobilitySink, mobility;

  Ptr<PositionAllocator> pos;

  Ptr<WossListPositionAllocator> posSink = CreateObject<WossListPositionAllocator> ();
  posSink->Add (sinkCoord);

  if (m_posAllocSelector == 0)
    {
      pos = CreateObject<WossListPositionAllocator> ();
      Ptr<WossListPositionAllocator> posCast = DynamicCast<WossListPositionAllocator> (pos);

      for (uint32_t i = 0; i < nNodes; i++)
        {
          woss::CoordZ nodeCoord = woss::CoordZ (woss::Coord::getCoordFromBearing (sinkCoord, M_PI / 2.0, (i + 1) * 500.0), depth);
          posCast->Add (nodeCoord);
        }
    }
  else if (m_posAllocSelector == 1)
    {
      pos = CreateObject<WossGridPositionAllocator> ();

      pos->SetAttribute ("MinLatitude", DoubleValue (sinkLatitude));
      pos->SetAttribute ("MinLongitude", DoubleValue (sinkLongitude));
      pos->SetAttribute ("Depth", DoubleValue (depth));
      pos->SetAttribute ("DeltaLatitude", DoubleValue (500.0));
      pos->SetAttribute ("DeltaLongitude", DoubleValue (500.0));
      pos->SetAttribute ("LayoutType", EnumValue (WossGridPositionAllocator::COLUMN_FIRST));
      pos->SetAttribute ("GridWidth", UintegerValue (2));
    }
  else if (m_posAllocSelector == 2)
    {
      pos = CreateObject<WossRandomRectanglePositionAllocator> ();

      pos->SetAttribute ("Latitude", StringValue ("ns3::UniformRandomVariable[Min=42.59|Max=42.6]"));
      pos->SetAttribute ("Longitude", StringValue ("ns3::UniformRandomVariable[Min=10.125|Max=10.127]"));
      pos->SetAttribute ("Depth", DoubleValue (depth));
    }
  else if (m_posAllocSelector == 3)
    {
      pos = CreateObject<WossRandomDiscPositionAllocator> ();

      pos->SetAttribute ("Latitude", DoubleValue (sinkLatitude));
      pos->SetAttribute ("Longitude", DoubleValue (sinkLongitude));
      pos->SetAttribute ("Depth", DoubleValue (depth));
    }
  else if (m_posAllocSelector == 4)
    {
      pos = CreateObject<WossUniformDiscPositionAllocator> ();

      pos->SetAttribute ("Latitude", DoubleValue (sinkLatitude));
      pos->SetAttribute ("Longitude", DoubleValue (sinkLongitude));
      pos->SetAttribute ("Depth", DoubleValue (depth));
    }
  else
    {
      NS_FATAL_ERROR ("m_posAllocSelector:" << m_posAllocSelector << " > 4 provided!");
    }

  mobilitySink.SetPositionAllocator (posSink);
  mobility.SetPositionAllocator (pos);

  mobilitySink.SetMobilityModel ("ns3::WossWaypointMobilityModel", "InitialPositionIsWaypoint", BooleanValue (true));
  mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");

  mobilitySink.Install (sink);
  mobility.Install (nodes);

  Ptr<Node> nodeSink = sink.Get (0);
  Ptr<WossWaypointMobilityModel> sinkMob = nodeSink->GetObject<WossWaypointMobilityModel> ();
  NS_ASSERT (sinkMob != nullptr);

  for (int cnt = 0; cnt < 5; ++cnt)
    {
      Waypoint wp ( Seconds ((cnt + 1.0) * 10.0), CreateVectorFromCoords (42.59, 10.125 + (cnt + 1.0) * 0.05, depth));
      sinkMob->AddWaypoint (wp);
    }

  PacketSocketHelper pktskth;
  pktskth.Install (nodes);
  pktskth.Install (sink);

  PacketSocketAddress socket;
  socket.SetSingleDevice (sinkDev.Get (0)->GetIfIndex ());
  socket.SetPhysicalAddress (sinkDev.Get (0)->GetAddress ());
  socket.SetProtocol (0);

  OnOffHelper app ("ns3::PacketSocketFactory", Address (socket));
  app.SetAttribute ("OnTime", StringValue ("ns3::ConstantRandomVariable[Constant=1]"));
  app.SetAttribute ("OffTime", StringValue ("ns3::ConstantRandomVariable[Constant=0]"));
  app.SetAttribute ("DataRate", DataRateValue (m_totalRate));
  app.SetAttribute ("PacketSize", UintegerValue (m_pktSize));

  ApplicationContainer apps = app.Install (nodes);

  apps.Start (Seconds (0.5));
  apps.Stop (m_simTime + Seconds (0.5));

  Ptr<Node> sinkNode = sink.Get (0);
  TypeId psfid = TypeId::LookupByName ("ns3::PacketSocketFactory");

  Ptr<Socket> sinkSocket = Socket::CreateSocket (sinkNode, psfid);
  sinkSocket->Bind (socket);
  sinkSocket->SetRecvCallback (MakeCallback (&Experiment::ReceivePacket, this));

  Simulator::Stop (m_simTime + Seconds (0.6));
  Simulator::Run ();
  Simulator::Destroy ();

  return m_bytesTotal;
}
int
main (int argc, char *argv[])
{

  LogComponentEnable ("WossAlohaExample", LOG_LEVEL_ALL);
//  LogComponentEnable ("WossHelper", LOG_LEVEL_ALL);
//  LogComponentEnable ("WossChannel", LOG_LEVEL_ALL);
//  LogComponentEnable ("WossPropModel", LOG_LEVEL_ALL);
//  LogComponentEnable ("UanChannel", LOG_LEVEL_ALL);
//  LogComponentEnable ("UanTransducerHd", LOG_LEVEL_ALL);
//  LogComponentEnable ("UanPhyGen", LOG_LEVEL_ALL);
//  LogComponentEnable ("UanPropModelThorp", LOG_LEVEL_ALL);
//  LogComponentEnable ("WossPositionAllocator", LOG_LEVEL_ALL);
//  LogComponentEnable ("WossWaypointMobilityModel", LOG_LEVEL_ALL);

  Experiment exp;

  CommandLine cmd;
  cmd.AddValue ("TotalRate", "Total channel capacity", exp.m_totalRate);
  cmd.AddValue ("PosAllocSelector", "Position Allocator Selector: 0 list, 1 grid, 2 random rectangle, 3 random disc, 4 uniform disc", exp.m_posAllocSelector);
  cmd.AddValue ("UseMultithread", "flag to set the WOSS multithread option", exp.m_useMultithread);
  cmd.AddValue ("UseThreadPool", "flag to set the WOSS multithread Thread pool option", exp.m_useThreadPool);
  cmd.AddValue ("UseTimeEvolution", "flag to set the WOSS time evolution option", exp.m_useTimeEvolution);
  cmd.AddValue ("BellhopModel", "Bellhop model: 0 = 2D, 1 = 3D (default), 2 = N2D", exp.m_bellhopModel);
  cmd.AddValue ("NumberNodes", "Number of nodes", exp.m_numNodes);
  cmd.AddValue ("PktSize", "Packet size in bytes", exp.m_pktSize);
  cmd.AddValue ("SimTime", "Simulation time per trial", exp.m_simTime);
  cmd.Parse (argc, argv);

  uint32_t bytesRx = exp.Run (exp.m_numNodes);

  NS_LOG_DEBUG ("Received a total of " << bytesRx << " bytes at sink");

}

#endif // NS3_WOSS_SUPPORT


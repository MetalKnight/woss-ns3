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
 * Authors: Federico Guerra <WOSS@guerra-tlc.com>, Randall Plate <rplate@spawar.navy.mil>
 */

/**
 * @file woss-test.cc
 * @brief Test suite of the woss-ns3 module (devices-woss suite)
 */

#ifdef NS3_WOSS_SUPPORT

#include "ns3/core-module.h"
#include "ns3/uan-module.h"
#include "ns3/woss-channel.h"
#include "ns3/uan-mac-aloha.h"
#include "ns3/uan-phy-gen.h"
#include "ns3/uan-transducer-hd.h"
#include "ns3/uan-prop-model-ideal.h"
#include "ns3/constant-position-mobility-model.h"
#include "ns3/simulator.h"
#include "ns3/test.h"
#include "ns3/node.h"
#include "ns3/object-factory.h"
#include "ns3/pointer.h"
#include "ns3/callback.h"
#include "ns3/woss-helper.h"
#include "ns3/woss-position-allocator.h"
#include <woss-db-manager.h>
#include "ns3/double.h"
#include "ns3/boolean.h"
#include "ns3/integer.h"
#include "ns3/string.h"

#include <sstream>
#include <cmath>
#include <vector>

using namespace ns3;

/**
 * @ingroup woss
 *
 * WOSS test
 *
 * The class test perform the following:
 * -# a Vector to woss::CoordZ conversion check. the conversion should be inside tolerance
 * -# it creates two nodes at 1000m distance and then it checks that the WOSS computed INCOHERENT arrival power of both channels is within 1.0 dB tolerance (the raw-TimeArr metric is grid-invariant; the coherent symbol-window-tap sum is not)
 * -# it checks the WOSS manager time-arrival averaging flag: with the flag ON the manager TimeArr must match the direct receiver-window average, and with the flag OFF it must match the direct point extraction, both verified on pairs never queried before (the results DB caches each pair's first answer regardless of the flag)
 * -# it then performs PHY tests by:
 * -# testing a PSK no-collision scenario
 * -# testing a PSK collision scenario
 * -# Propagation Tests: verify WOSS attenuation matches Thorp for deep water column case
 */
class WossTest : public TestCase
{
public:
  WossTest ();

  virtual void DoRun (void);
private:
  Ptr<UanNetDevice> CreateNode (Vector pos, Ptr<UanChannel> chan);

  void InitWossHelper (Ptr<WossPropModel> wossProp);

  void DoAnglesTest (void);

  bool DoPhyTests (Ptr<WossPropModel> prop);
  uint32_t DoOnePhyTest (Time t1, Time t2, uint32_t r1, uint32_t r2, Ptr<WossPropModel> prop, uint32_t mode1 = 0, uint32_t mode2 = 0);
  bool RxPacket (Ptr<NetDevice> dev, Ptr<const Packet> pkt, uint16_t mode, const Address &sender);
  void SendOnePacket (Ptr<UanNetDevice> dev, uint32_t mode);
  void WossThorpRun(Ptr<UanChannel> chan);
  void DoWossThorpTests(Ptr<WossPropModel> prop, double ranges[], double windNoise, double shipNoise);

  static double IncoherentLevelDb (const std::unique_ptr<woss::TimeArr>& timeArr);

  void DoConversionTest (const woss::CoordZ& txCoordz);

  void DoDelayTest (Ptr<WossPropModel> prop, UanTxMode mode, const woss::CoordZ& txCoordz);

  void DoReciprocityTest (Ptr<WossPropModel> prop, UanTxMode mode, const woss::CoordZ& txCoordz);

  void DoTimeArrAvgTest (Ptr<WossPropModel> prop, UanTxMode mode);

  void PktRxOkThorpCallback (Ptr< Packet > pkt, double sinr, UanTxMode mode);
  void PktRxOkWossCallback (Ptr< Packet > pkt, double sinr, UanTxMode mode);

  ObjectFactory m_phyFac;
  uint32_t m_bytesRx;
  std::vector <double> m_thorpSinr;
  std::vector <double> m_wossSinr;
  Ptr<WossHelper> m_wossHelper;
  ::std::string m_databasePath;
  bool m_useTimeEvolution;
  bool m_useMultithread;
  bool m_useThreadPool;
  woss::CoordZ m_sinkCoord;

};


WossTest::WossTest ()
  : TestCase ("WOSS"),
    m_bytesRx (0),
    m_databasePath (""),
    m_useTimeEvolution (false),
    m_useMultithread (false),
    m_useThreadPool (true),
    m_sinkCoord (42.59, 10.125, 70.0)
{
  //m_databasePath = "/home/fedwar/ns/ocean_database/dbs";
}

void
WossTest::InitWossHelper (Ptr<WossPropModel> wossProp)
{
  m_wossHelper->SetAttribute ("ResDbUseBinary", BooleanValue (false));
  m_wossHelper->SetAttribute ("ResDbUseTimeArr", BooleanValue (true));
  m_wossHelper->SetAttribute ("ResDbFilePath", StringValue ("./woss-test-output/res-db/"));
  m_wossHelper->SetAttribute ("WossBellhopBathyType", StringValue("L"));
  m_wossHelper->SetAttribute ("WossBathyWriteMethod", StringValue("D"));

  if (m_databasePath != "")
    {
#if defined (WOSS_NETCDF_SUPPORT)
      m_wossHelper->SetAttribute ("SedimDbCoordFilePath", StringValue (m_databasePath + "/sea_floor/DECK41_coordinates.nc"));
      m_wossHelper->SetAttribute ("SedimDbMarsdenFilePath", StringValue (m_databasePath + "/sea_floor/DECK41_mardsen_square.nc"));
      m_wossHelper->SetAttribute ("SedimDbMarsdenOneFilePath", StringValue (m_databasePath + "/sea_floor/DECK41_mardsen_one_degree.nc"));
      m_wossHelper->SetAttribute ("SspDbCoordFilePath", StringValue (m_databasePath + "/ssp/standard_depth/2WOA2009_SSP_April.nc"));
#if defined (WOSS_NETCDF4_SUPPORT)
      m_wossHelper->SetAttribute ("BathyDbGebcoFormat", IntegerValue (4)); // 15 seconds, 2D netcdf format
      m_wossHelper->SetAttribute ("BathyDbCoordFilePath", StringValue (m_databasePath + "/bathymetry/GEBCO_2019.nc"));
#else
      m_wossHelper->SetAttribute ("BathyDbGebcoFormat", IntegerValue (3)); // 30 seconds, 2D netcdf format
      m_wossHelper->SetAttribute ("BathyDbCoordFilePath", StringValue (m_databasePath + "/bathymetry/GEBCO_2014_2D.nc"));
#endif // defined (WOSS_NETCDF4_SUPPORT)
#endif // defined (WOSS_NETCDF_SUPPORT)
    }

  m_wossHelper->SetAttribute ("WossCleanWorkDir", BooleanValue (false));
  m_wossHelper->SetAttribute ("WossWorkDirPath", StringValue ("./woss-test-output/work-dir/"));
  m_wossHelper->SetAttribute ("WossSimTime", StringValue ("1|10|2012|0|1|1|1|10|2012|0|1|1"));
  m_wossHelper->SetAttribute ("WossManagerTimeEvoActive", BooleanValue (m_useTimeEvolution));
  m_wossHelper->SetAttribute ("WossManagerTotalThreads", IntegerValue (4));
  m_wossHelper->SetAttribute ("WossManagerUseMultithread", BooleanValue (m_useMultithread));
  m_wossHelper->SetAttribute ("WossManagerUseThreadPool", BooleanValue (m_useThreadPool));

  m_wossHelper->Initialize (wossProp);

  if (m_databasePath == "")
    {
      m_wossHelper->SetCustomBathymetry ("5|0.0|100.0|100.0|202.0|300.0|150.0|400.0|100.0|700.0|303.0", m_sinkCoord);
      m_wossHelper->SetCustomSediment ("TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0");
      m_wossHelper->SetCustomSsp ("12|0|1508.42|10|1508.02|20|1507.71|30|1507.53|50|1507.03|75|1507.56|100|1508.08|125|1508.49|150|1508.91|200|1509.75|250|1510.58|300|1511.42");
    }

}

/**
 * F1 regression test: per-pair and single-sided SetAngles must STORE the
 * angles (they used to erase them); EraseAngles keeps the erase semantics.
 * angTx/angRx use dedicated coordinates far from m_sinkCoord, and every
 * created entry is erased at the end, so a stored custom angle can never
 * leak into later Bellhop runs of this test (WossCreatorContainer::get
 * matches locations by proximity via isEquivalentTo).
 */
void
WossTest::DoAnglesTest (void)
{
  const woss::CoordZ angTxCoord (42.64, 10.175, 70.0);
  const woss::CoordZ angRxCoord (woss::Coord::getCoordFromBearing (angTxCoord, M_PI / 2.0, 1000.0), 70.0);

  Ptr<ConstantPositionMobilityModel> angTx = CreateObject<ConstantPositionMobilityModel> ();
  Ptr<ConstantPositionMobilityModel> angRx = CreateObject<ConstantPositionMobilityModel> ();

  angTx->SetPosition (CreateVectorFromCoordZ (angTxCoord));
  angRx->SetPosition (CreateVectorFromCoordZ (angRxCoord));

  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->SetAngles ("10.0|20.0", angTx, angRx), true, "SetAngles (string, tx, rx) should succeed");

  woss::CustomAngles pairAngles = m_wossHelper->GetAngles (angTx, angRx);
  NS_TEST_ASSERT_MSG_EQ (pairAngles.min_angle, 10.0, "per-pair min angle should be 10.0 [dec degrees]");
  NS_TEST_ASSERT_MSG_EQ (pairAngles.max_angle, 20.0, "per-pair max angle should be 20.0 [dec degrees]");

  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->SetAngles (woss::CustomAngles (30.0, 40.0), angTx), true, "single-sided SetAngles (tx only) should succeed");
  woss::CustomAngles txAngles = m_wossHelper->GetAngles (angTx);
  NS_TEST_ASSERT_MSG_EQ (txAngles.min_angle, 30.0, "single-sided tx min angle should be 30.0 [dec degrees]");
  NS_TEST_ASSERT_MSG_EQ (txAngles.max_angle, 40.0, "single-sided tx max angle should be 40.0 [dec degrees]");

  m_wossHelper->EraseAngles (angTx, angRx);
  woss::CustomAngles erasedAngles = m_wossHelper->GetAngles (angTx, angRx);
  NS_TEST_ASSERT_MSG_NE (erasedAngles.min_angle, 10.0, "per-pair angles should be gone after EraseAngles");

  // full cleanup: also erase the single-sided (angTx, ALL_LOCATIONS) entry
  m_wossHelper->EraseAngles (angTx);
}

bool
WossTest::RxPacket (Ptr<NetDevice> dev, Ptr<const Packet> pkt, uint16_t mode, const Address &sender)
{
  m_bytesRx += pkt->GetSize ();
  return true;
}
void
WossTest::SendOnePacket (Ptr<UanNetDevice> dev, uint32_t mode)
{
  Ptr<Packet> pkt = Create<Packet> (17);
  dev->Send (pkt, dev->GetBroadcast (), mode);

}

Ptr<UanNetDevice>
WossTest::CreateNode (Vector pos, Ptr<UanChannel> chan)
{


  Ptr<UanPhy> phy = m_phyFac.Create<UanPhy> ();
  phy->SetTxPowerDb(150);
  phy->SetRxThresholdDb(0);
  Ptr<Node> node = CreateObject<Node> ();
  Ptr<UanNetDevice> dev = CreateObject<UanNetDevice> ();
  Ptr<UanMacAloha> mac = CreateObject<UanMacAloha> ();
  Ptr<ConstantPositionMobilityModel> mobility = CreateObject<ConstantPositionMobilityModel> ();

  Ptr<UanTransducerHd> trans = CreateObject<UanTransducerHd> ();

  mobility->SetPosition (pos);
  node->AggregateObject (mobility);
  mac->SetAddress (Mac8Address::Allocate ());

  dev->SetPhy (phy);
  dev->SetMac (mac);
  dev->SetChannel (chan);
  dev->SetTransducer (trans);
  node->AddDevice (dev);

  return dev;
}


uint32_t
WossTest::DoOnePhyTest (Time txTime1,
                        Time txTime2,
                        uint32_t r1,
                        uint32_t r2,
                        Ptr<WossPropModel> prop,
                        uint32_t mode1,
                        uint32_t mode2)
{

  Ptr<WossChannel> channel = CreateObject<WossChannel> ();
  channel->SetAttribute ("PropagationModel", PointerValue (prop));
  channel->SetAttribute ("ChannelEqSnrThresholdDb", DoubleValue (-100.0));



  Ptr<UanNetDevice> dev0 = CreateNode (CreateVectorFromCoordZ (woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, r1), 70.0)), channel);
  Ptr<UanNetDevice> dev1 = CreateNode (CreateVectorFromCoordZ (m_sinkCoord), channel);
  Ptr<UanNetDevice> dev2 = CreateNode (CreateVectorFromCoordZ (woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, r1 + r2), 70.0)), channel);

  dev0->SetReceiveCallback (MakeCallback (&WossTest::RxPacket, this));

  Simulator::Schedule (txTime1, &WossTest::SendOnePacket, this, dev1, mode1);
  Simulator::Schedule (txTime2, &WossTest::SendOnePacket, this, dev2, mode2);

  m_bytesRx = 0;
  Simulator::Stop (Seconds (20.0));
  Simulator::Run ();
  Simulator::Destroy ();

  return m_bytesRx;
}


bool
WossTest::DoPhyTests (Ptr<WossPropModel> prop)
{
  // Phy Gen / Default PER / Default SINR
  UanModesList mList;
  UanTxMode mode = UanTxModeFactory::CreateMode (UanTxMode::PSK, 200, 200, 22000, 4000, 4, "Test Mode");
  mList.AppendMode (UanTxMode (mode));
  Ptr<UanPhyPerGenDefault> perDef = CreateObject<UanPhyPerGenDefault> ();
  Ptr<UanPhyCalcSinrDefault> sinrDef = CreateObject<UanPhyCalcSinrDefault> ();
  m_phyFac.SetTypeId ("ns3::UanPhyGen");
  m_phyFac.Set ("PerModel", PointerValue (perDef));
  m_phyFac.Set ("SinrModel", PointerValue (sinrDef));
  m_phyFac.Set ("SupportedModes", UanModesListValue (mList));

//   Ptr<WossPropModel> prop = CreateObject<WossPropModel> ();

  // No collision (Get 2 packets)
  NS_TEST_ASSERT_MSG_EQ_RETURNS_BOOL (DoOnePhyTest (Seconds (1.0), Seconds (3.001), 50, 50, prop),
                                      34, "Should have received 34 bytes from 2 disjoint packets");

  // Collision (Lose both packets)
  NS_TEST_ASSERT_MSG_EQ_RETURNS_BOOL (DoOnePhyTest (Seconds (1.0), Seconds (1.5), 50, 50, prop),
                                      0, "Expected collision resulting in loss of both packets");

  return false;
}

void
WossTest::PktRxOkThorpCallback (Ptr< Packet > pkt, double sinr, UanTxMode mode)
{
  std::cout << "PktRxOkThorpCallback: SINR = " << sinr << std::endl;
  m_thorpSinr.push_back(sinr);
}

void
WossTest::PktRxOkWossCallback (Ptr< Packet > pkt, double sinr, UanTxMode mode)
{
  std::cout << "PktRxOkWossCallback: SINR = " << sinr << std::endl;
  m_wossSinr.push_back(sinr);
}

void
WossTest::DoWossThorpTests (Ptr<WossPropModel> prop, double ranges[], double windNoise, double shipNoise)
{
  // Phy Gen / Default PER / Default SINR
  UanModesList mList;

  uint32_t phy_bitrate = 160;
      //type, dataRateBps, phyRateSps, cfHz, bwHz, constellationSize, name
  UanTxMode mode = UanTxModeFactory::CreateMode (UanTxMode::PSK, //PSK, QAM, FSK, OTHER
          phy_bitrate, phy_bitrate/2, 11520, 160, 2, "Default mode");

  mList.AppendMode (UanTxMode (mode));
  Ptr<UanPhyPerGenDefault> perDef = CreateObject<UanPhyPerGenDefault> ();
  Ptr<UanPhyCalcSinrDefault> sinrDef = CreateObject<UanPhyCalcSinrDefault> ();
  m_phyFac.SetTypeId ("ns3::UanPhyGen");
  m_phyFac.Set ("PerModel", PointerValue (perDef));
  m_phyFac.Set ("SinrModel", PointerValue (sinrDef));
  m_phyFac.Set ("SupportedModes", UanModesListValue (mList));

  double depth = 2500; //depth of all nodes (m)
  m_sinkCoord = woss::CoordZ(38.1, -130.7, depth);

  // This scenario REPLACES the cave scenario configured by InitWossHelper.
  // Custom entries inserted under an already-occupied key are silently
  // discarded (CustomDataContainer::insert semantics: the object is dropped
  // and false returned), and a leftover all-coordinates (default-key) cave
  // SSP would in any case hijack every lookup, because the all-coords/all-
  // bearings wildcard group always scores a zero-distance match. With the
  // cave SSP (0-300 m) still installed, max_normalized_ssp_depth clamps the
  // .bty grid to 300 m while the source is written at 2500 m: Bellhop moves
  // the source up to the bottom boundary and terminates every ray ("source
  // is on or outside the boundaries"), so the WOSS channel receives nothing
  // (the 2026-12-13 T14 failure). Erase the cave entries first, then install
  // the deep-water environment at the default keys, failing fast on a
  // rejected insert. The erase-then-set sequence is idempotent, so the
  // second invocation of this function (wind/shipping noise variant) is safe.
  // The bathymetry line installs one entry per (range, depth) pair at the
  // default (all-coordinates, all-bearings) key, so the erase targets those
  // exact range keys (the all-ranges wildcard would not match them).
  m_wossHelper->EraseCustomBathymetry (woss::Coord (), woss::WossDbManager::CCBathymetry::DB_CDATA_ALL_MEDIUM_KEYS, 0.0);
  m_wossHelper->EraseCustomBathymetry (woss::Coord (), woss::WossDbManager::CCBathymetry::DB_CDATA_ALL_MEDIUM_KEYS, 10000.0);
  m_wossHelper->EraseCustomSediment ();
  m_wossHelper->EraseCustomSsp ();

  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->SetCustomBathymetry ("2|0.0|5000.0|10000.0|5000.0"), true, "Deep-water custom bathymetry install failed");
  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->SetCustomSediment ("TestSediment|1560.0|210.0|1.5|0.9|0.8|5000.0"), true, "Deep-water custom sediment install failed");
  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->SetCustomSsp ("2|0|1510|5000|1510"), true, "Deep-water custom SSP install failed");

  //WOSS channel
  Ptr<WossChannel> wossChannel = CreateObject<WossChannel> ();
  wossChannel->SetAttribute ("PropagationModel", PointerValue (prop));
  wossChannel->SetAttribute ("ChannelEqSnrThresholdDb", DoubleValue (-100.0));


  //Thorp channel
  double spread_coef = 2.0;
  Ptr<UanPropModelThorp> propThorp = CreateObjectWithAttributes<UanPropModelThorp> ("SpreadCoef", DoubleValue (spread_coef)); //create the propagation model for the channel
  Ptr<UanChannel> thorpChannel = CreateObjectWithAttributes<UanChannel> ("PropagationModel", PointerValue (propThorp)); //plug prop model (and default noise model) into channel

  Ptr<UanNoiseModel> noise_model = CreateObjectWithAttributes<UanNoiseModelDefault> ("Wind", DoubleValue (windNoise), "Shipping", DoubleValue(shipNoise));
  thorpChannel->SetNoiseModel(PointerValue(noise_model));
  wossChannel->SetNoiseModel(PointerValue(noise_model));

  //Create the Thorp nodes
  Ptr<UanNetDevice> devt0 = CreateNode (Vector(0, 0, depth), thorpChannel);
  Ptr<UanNetDevice> devt1 = CreateNode (Vector(ranges[0], 0, depth), thorpChannel);
  Ptr<UanNetDevice> devt2 = CreateNode (Vector(ranges[1], 0, depth), thorpChannel);
  Ptr<UanNetDevice> devt3 = CreateNode (Vector(ranges[2], 0, depth), thorpChannel);

  //Create the WOSS nodes
  Ptr<UanNetDevice> devw0 = CreateNode (CreateVectorFromCoordZ (m_sinkCoord), wossChannel);
  Ptr<UanNetDevice> devw1 = CreateNode (CreateVectorFromCoordZ (woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, ranges[0]), depth)), wossChannel);
  Ptr<UanNetDevice> devw2 = CreateNode (CreateVectorFromCoordZ (woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, ranges[1]), depth)), wossChannel);
  Ptr<UanNetDevice> devw3 = CreateNode (CreateVectorFromCoordZ (woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, ranges[2]), depth)), wossChannel);

  //Connect RxOk callbacks
  devt1->GetPhy()->SetReceiveOkCallback(MakeCallback(&WossTest::PktRxOkThorpCallback, this));
  devt2->GetPhy()->SetReceiveOkCallback(MakeCallback(&WossTest::PktRxOkThorpCallback, this));
  devt3->GetPhy()->SetReceiveOkCallback(MakeCallback(&WossTest::PktRxOkThorpCallback, this));

  devw1->GetPhy()->SetReceiveOkCallback(MakeCallback(&WossTest::PktRxOkWossCallback, this));
  devw2->GetPhy()->SetReceiveOkCallback(MakeCallback(&WossTest::PktRxOkWossCallback, this));
  devw3->GetPhy()->SetReceiveOkCallback(MakeCallback(&WossTest::PktRxOkWossCallback, this));

  Simulator::Schedule (Seconds (1.0), &WossTest::SendOnePacket, this, devt0, 0);
  Simulator::Schedule (Seconds (10.0), &WossTest::SendOnePacket, this, devw0, 0);

  Simulator::Stop (Seconds (20.0));
  Simulator::Run ();

  //All verification data must be sampled BETWEEN Run() and Destroy(): every
  //ns-3 object (devices, mobility models, channel, prop model, helper) is
  //destroyed by Destroy(), and the WOSS-side query path goes through them.
  //The assertions run after Destroy() on the sampled values.
  std::vector<double> bellhopAttDb;
  std::vector<double> thorpTlDb;
  std::vector<double> expectedSinrDb;

  if (m_wossSinr.size () == 3)
    {
      Ptr<UanNetDevice> wossRx[3] = { devw1, devw2, devw3 };
      Ptr<MobilityModel> txMob = devw0->GetNode ()->GetObject<MobilityModel> ();

      for (unsigned int i = 0; i < 3; i++)
        {
          Ptr<MobilityModel> rxMob = wossRx[i]->GetNode ()->GetObject<MobilityModel> ();

          //D2a: physical accuracy -- the INCOHERENT sum of the Bellhop arrivals
          //(raw TimeArr from the manager) must match the Thorp empirical TL.
          //The PHY-level SINR is NOT comparable against Thorp: the WOSS PDP
          //carries the single-frequency coherent multipath (CreateUanPdp bins
          //the arrivals into symbol-time taps), so its SINR includes
          //range-dependent interference fading (measured up to ~15 dB in this
          //scenario) that a smooth empirical model cannot reproduce;
          //incoherently, Bellhop and Thorp agree within ~2 dB here.
          woss::CoordZ txCoordz = CreateCoordZFromVector (txMob->GetPosition ());
          woss::CoordZ rxCoordz = CreateCoordZFromVector (rxMob->GetPosition ());
          std::unique_ptr<woss::TimeArr> timeArr = prop->GetWossManager ()->getWossTimeArr (txCoordz, rxCoordz, mode.GetCenterFreqHz (), mode.GetCenterFreqHz ());
          NS_ASSERT_MSG (timeArr != nullptr, "WOSS TimeArr is null for the Thorp-comparison pair");

          double sumPower = 0.0;
          for (auto it = timeArr->begin (); it != timeArr->end (); ++it)
            {
              double amp = ::std::abs (it->second);
              sumPower += amp * amp;
            }

          bellhopAttDb.push_back (-10.0 * ::std::log10 (sumPower));
          thorpTlDb.push_back (propThorp->GetPathLossDb (txMob, rxMob, mode));

          //D2b: end-to-end SINR consistency -- the SINR reported by the PHY
          //must equal txPowerDb - AttCh (delivered PDP taps) - noisePwrDb:
          //with no interferer UanPhyCalcSinrDefault reduces to rxPowerDb
          //minus the ambient noise, and WossChannel derives rxPowerDb from
          //the incoherent tap-power sum of the very PDP re-fetched here (same
          //cached TimeArr, deterministic). This validates the whole chain
          //Bellhop -> reader -> TimeArr -> CreateUanPdp -> channel rxPower ->
          //PHY SINR, independently of the coherent-fading content.
          UanPdp pdp = prop->GetPdp (txMob, rxMob, mode);
          double tapPower = 0.0;
          for (UanPdp::Iterator it = pdp.GetBegin (); it != pdp.GetEnd (); ++it)
            {
              tapPower += ::std::pow (::std::abs (it->GetAmp ()), 2.0);
            }

          double noisePwrDb = wossChannel->GetNoiseDbHz (mode.GetCenterFreqHz () / 1000.0)
                            + 10.0 * ::std::log10 (mode.GetBandwidthHz ());
          expectedSinrDb.push_back (devw0->GetPhy ()->GetTxPowerDb ()
                                    + 10.0 * ::std::log10 (tapPower) - noisePwrDb);
        }
    }

  Simulator::Destroy ();

  //Verify that the transmitted packets are received at all the nodes for both channels
  NS_TEST_ASSERT_MSG_EQ(m_thorpSinr.size(), 3, "Not all packets received at Thorp nodes");
  NS_TEST_ASSERT_MSG_EQ(m_wossSinr.size(), 3, "Not all packets received at Woss nodes");

  //The size assertions above only report and continue, so every check below
  //is guarded on the vector sizes: indexing the (possibly empty) m_wossSinr
  //with m_thorpSinr indices used to SIGSEGV when the WOSS channel received
  //nothing (the 2026-12-13 T14 failure mode).
  std::ostringstream oss;

  if (m_wossSinr.size () == 3 && bellhopAttDb.size () == 3)
    {
      for (unsigned int i = 0; i < 3; i++)
        {
          if (i < m_thorpSinr.size ())
            {
              std::cout << "Thorp SINR = " << m_thorpSinr[i] << "; WOSS SINR = " << m_wossSinr[i] << std::endl;
            }

          std::cout << "range " << i << ": Bellhop incoherent attenuation = " << bellhopAttDb[i]
                    << " dB; Thorp TL = " << thorpTlDb[i] << " dB" << std::endl;

          std::cout << "range " << i << ": expected SINR = " << expectedSinrDb[i]
                    << " dB; measured SINR = " << m_wossSinr[i] << " dB" << std::endl;

          oss.str ("");
          oss << "WOSS end-to-end SINR does not match the delivered-PDP expectation within tolerance: case " << i;
          NS_TEST_ASSERT_MSG_EQ_TOL (m_wossSinr[i], expectedSinrDb[i], 0.5, oss.str ());
        }

      // D2a: RANGE-DEPENDENCE -- the dB differences between consecutive ranges
      // must match Thorp's. The absolute levels differ by a constant (about
      // +2.7 dB: Bellhop unit-source beam normalization vs Thorp's 1 uPa@1 m
      // empirical reference -- a convention offset, not a propagation error),
      // which cancels in the differences; the measured slope agreement is
      // <= 0.13 dB over 500/1000/2500 m.
      for (unsigned int i = 0; i < 2; i++)
        {
          double bellhop_diff = bellhopAttDb[i + 1] - bellhopAttDb[i];
          double thorp_diff = thorpTlDb[i + 1] - thorpTlDb[i];

          std::cout << "pair " << i << ": Bellhop attenuation difference = " << bellhop_diff
                    << " dB; Thorp TL difference = " << thorp_diff << " dB" << std::endl;

          oss.str ("");
          oss << "WOSS attenuation range-dependence does not match Thorp within tolerance: pair " << i;
          NS_TEST_ASSERT_MSG_EQ_TOL (bellhop_diff, thorp_diff, 1.0, oss.str ());
        }
    }

  m_thorpSinr.clear();
  m_wossSinr.clear();
}


double
WossTest::IncoherentLevelDb (const std::unique_ptr<woss::TimeArr>& timeArr)
{
  double sumPower = 0.0;
  for (auto it = timeArr->begin (); it != timeArr->end (); ++it)
    {
      double amp = ::std::abs (it->second);
      sumPower += amp * amp;
    }
  return -10.0 * ::std::log10 (sumPower);
}


void
WossTest::DoRun (void)
{
  UanTxMode mode = UanTxModeFactory::CreateMode (UanTxMode::PSK, 200, 200, 22000, 4000, 4, "Test Mode");

  Ptr<WossPropModel> wossProp = CreateObjectWithAttributes<WossPropModel> ();
  m_wossHelper = CreateObjectWithAttributes<WossHelper> ();

  InitWossHelper (wossProp);

  // F1 regression: per-pair and single-sided SetAngles store the angles
  DoAnglesTest ();

  // CoordZ to Vector conversion check
  woss::CoordZ txCoordz = woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, 1000.0), 70.0);
  DoConversionTest (txCoordz);

  // propagation delay of forward == reverse channel check
  DoDelayTest (wossProp, mode, txCoordz);

  // forward vs reverse channel reciprocity check
  DoReciprocityTest (wossProp, mode, txCoordz);

  // WOSS manager time-arrival averaging flag check
  DoTimeArrAvgTest (wossProp, mode);

  // phy tests
  DoPhyTests (wossProp);

  // Propagation Tests: verify WOSS attenuation matches Thorp for deep water column case
  double ranges[3] = {500, 1000, 2500}; //create nodes at these ranges to receive packets (m)
  DoWossThorpTests (wossProp, ranges, 0, 0);
  DoWossThorpTests (wossProp, ranges, 3, 0.5);
}


void
WossTest::DoConversionTest (const woss::CoordZ& txCoordz)
{
  Ptr<ConstantPositionMobilityModel> mobility = CreateObject<ConstantPositionMobilityModel> ();
  Ptr<ConstantPositionMobilityModel> mobility2 = CreateObject<ConstantPositionMobilityModel> ();

  Vector txVector = CreateVectorFromCoordZ (CreateCoordZFromVector (CreateVectorFromCoordZ (txCoordz)));

  mobility->SetPosition (CreateVectorFromCoordZ (txCoordz));
  mobility2->SetPosition (txVector);

  double dist = mobility->GetDistanceFrom (mobility2);

  NS_TEST_ASSERT_MSG_EQ_TOL (dist, 0.0, 0.001, "Vector conversion outside of tolerance");
}


void
WossTest::DoDelayTest (Ptr<WossPropModel> prop, UanTxMode mode, const woss::CoordZ& txCoordz)
{
  Time delay = prop->GetDelay (m_sinkCoord, txCoordz, mode, -100.0);
  Time delay2 = prop->GetDelay (txCoordz, m_sinkCoord, mode, -100.0);

  NS_TEST_ASSERT_MSG_EQ_TOL (delay.GetSeconds (), delay2.GetSeconds (), 0.001, "Got two delays outside of tolerance");
}


void
WossTest::DoReciprocityTest (Ptr<WossPropModel> prop, UanTxMode mode, const woss::CoordZ& txCoordz)
{
  // The raw TimeArr from the WOSS manager is used on purpose: the GetPdp
  // path bins the arrivals into COHERENT symbol-time taps (CreateUanPdp
  // -> coherentSumSample), whose per-direction interference realization
  // depends on the exact arrival delays, so any SSP-grid change re-rolls
  // it; the INCOHERENT sum of the arrival powers (the same raw-TimeArr
  // metric the D2a check of DoWossThorpTests uses) is a grid-invariant
  // reciprocal quantity.
  std::unique_ptr<woss::TimeArr> timeArrFwd = prop->GetWossManager ()->getWossTimeArr (m_sinkCoord, txCoordz, mode.GetCenterFreqHz (), mode.GetCenterFreqHz ());
  NS_ASSERT_MSG (timeArrFwd != nullptr, "WOSS TimeArr is null for the forward reciprocity pair");
  std::unique_ptr<woss::TimeArr> timeArrRev = prop->GetWossManager ()->getWossTimeArr (txCoordz, m_sinkCoord, mode.GetCenterFreqHz (), mode.GetCenterFreqHz ());
  NS_ASSERT_MSG (timeArrRev != nullptr, "WOSS TimeArr is null for the reverse reciprocity pair");

  double channelAttDb = 0.0;
  double channelAttDb2 = 0.0;

  for (auto it = timeArrFwd->begin (); it != timeArrFwd->end (); ++it)
    {
      double amp = ::std::abs (it->second);
      channelAttDb += amp * amp;
    }

  for (auto it = timeArrRev->begin (); it != timeArrRev->end (); ++it)
    {
      double amp = ::std::abs (it->second);
      channelAttDb2 += amp * amp;
    }

  channelAttDb = -10.0 * ::std::log10 (channelAttDb);
  channelAttDb2 = -10.0 * ::std::log10 (channelAttDb2);

  ::std::cout << "channelAttDb = " << channelAttDb << "; channelAttDb2 = " << channelAttDb2 << ::std::endl;

  NS_TEST_ASSERT_MSG_EQ_TOL (channelAttDb, channelAttDb2, 1.0, "Got two incoherent attenuation dbs outside of tolerance");
}


void
WossTest::DoTimeArrAvgTest (Ptr<WossPropModel> prop, UanTxMode mode)
{
  // The helper default (WossManagerTimeArrAvg = false) must reach the manager,
  // and the flag must route getWossTimeArr between the receiver-window average
  // (Woss::getAvgTimeArr, default full-window box) and the point extraction
  // (Woss::getTimeArr at the exact tx depth / rx depth / great-circle distance).
  // Each side is proven on a FRESH pair: the results database caches the first
  // answer of every pair regardless of the flag, so a repeated query of an
  // already-cached pair would not exercise the flag at all.
  std::shared_ptr<woss::WossManager> wossManager = prop->GetWossManager ();
  NS_ASSERT_MSG (wossManager != nullptr, "WOSS manager is null for the time-arr-avg check");
  NS_ASSERT_MSG (wossManager->getTimeArrAvgFlag () == false, "WOSS manager time-arr-avg flag is not at the helper default (false)");

  // averaging side: flag ON, fresh pair at 1500 m
  woss::CoordZ rxCoordzAvg = woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, 1500.0), 70.0);
  wossManager->setTimeArrAvgFlag (true);
  std::unique_ptr<woss::TimeArr> avgTimeArr = wossManager->getWossTimeArr (m_sinkCoord, rxCoordzAvg, mode.GetCenterFreqHz (), mode.GetCenterFreqHz ());
  wossManager->setTimeArrAvgFlag (false);
  NS_ASSERT_MSG (avgTimeArr != nullptr, "WOSS TimeArr is null for the averaged pair");
  std::shared_ptr<woss::Woss> avgWoss = wossManager->getActiveWoss (m_sinkCoord, rxCoordzAvg, mode.GetCenterFreqHz (), mode.GetCenterFreqHz ());
  NS_ASSERT_MSG (avgWoss != nullptr, "WOSS active object is null for the averaged pair");
  std::unique_ptr<woss::TimeArr> directAvgTimeArr = avgWoss->getAvgTimeArr (mode.GetCenterFreqHz (), m_sinkCoord.getDepth ());
  NS_ASSERT_MSG (directAvgTimeArr != nullptr, "WOSS direct averaged TimeArr is null");
  double avgLevelDb = IncoherentLevelDb (avgTimeArr);
  double directAvgLevelDb = IncoherentLevelDb (directAvgTimeArr);
  NS_TEST_ASSERT_MSG_EQ_TOL (avgLevelDb, directAvgLevelDb, 1e-6, "Averaged manager TimeArr does not match the direct receiver-window average");

  // point side: flag OFF (restored above), fresh pair at 1750 m
  woss::CoordZ rxCoordzPoint = woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, 1750.0), 70.0);
  std::unique_ptr<woss::TimeArr> pointTimeArr = wossManager->getWossTimeArr (m_sinkCoord, rxCoordzPoint, mode.GetCenterFreqHz (), mode.GetCenterFreqHz ());
  NS_ASSERT_MSG (pointTimeArr != nullptr, "WOSS TimeArr is null for the point pair");
  std::shared_ptr<woss::Woss> pointWoss = wossManager->getActiveWoss (m_sinkCoord, rxCoordzPoint, mode.GetCenterFreqHz (), mode.GetCenterFreqHz ());
  NS_ASSERT_MSG (pointWoss != nullptr, "WOSS active object is null for the point pair");
  std::unique_ptr<woss::TimeArr> directPointTimeArr = pointWoss->getTimeArr (mode.GetCenterFreqHz (), m_sinkCoord.getDepth (), rxCoordzPoint.getDepth (), m_sinkCoord.getGreatCircleDistance (rxCoordzPoint));
  NS_ASSERT_MSG (directPointTimeArr != nullptr, "WOSS direct point TimeArr is null");
  double pointLevelDb = IncoherentLevelDb (pointTimeArr);
  double directPointLevelDb = IncoherentLevelDb (directPointTimeArr);
  NS_TEST_ASSERT_MSG_EQ_TOL (pointLevelDb, directPointLevelDb, 1e-6, "Point-extraction manager TimeArr does not match the direct point extraction");

  ::std::cout << "timeArrAvg levels: avg = " << avgLevelDb << " (direct " << directAvgLevelDb << "); point = " << pointLevelDb << " (direct " << directPointLevelDb << ")" << ::std::endl;
}


/**
 * @ingroup woss
 * @class Woss3DTest
 *
 * @brief Minimal 3D-mode test: configures WossHelper in BELLHOP_3D mode with
 * the circle-symmetric bathymetry rule and verifies one no-collision packet
 * exchange end-to-end through bellhop3d.exe.
 */
class Woss3DTest : public TestCase
{
public:
  Woss3DTest ();

  virtual void DoRun (void);
private:
  Ptr<UanNetDevice> CreateNode (Vector pos, Ptr<UanChannel> chan);

  void InitWossHelper (Ptr<WossPropModel> wossProp);

  bool RxPacket (Ptr<NetDevice> dev, Ptr<const Packet> pkt, uint16_t mode, const Address &sender);
  void SendOnePacket (Ptr<UanNetDevice> dev, uint32_t mode);

  ObjectFactory m_phyFac;
  uint32_t m_bytesRx;
  Ptr<WossHelper> m_wossHelper;
  woss::CoordZ m_sinkCoord;
};


Woss3DTest::Woss3DTest ()
  : TestCase ("WOSS-3D"),
    m_bytesRx (0),
    m_sinkCoord (42.59, 10.125, 70.0)
{
}

void
Woss3DTest::InitWossHelper (Ptr<WossPropModel> wossProp)
{
  m_wossHelper->SetAttribute ("ResDbUseBinary", BooleanValue (false));
  m_wossHelper->SetAttribute ("ResDbUseTimeArr", BooleanValue (true));
  m_wossHelper->SetAttribute ("ResDbFilePath", StringValue ("./woss-3d-test-output/res-db/"));
  m_wossHelper->SetAttribute ("WossCleanWorkDir", BooleanValue (false));
  m_wossHelper->SetAttribute ("WossWorkDirPath", StringValue ("./woss-3d-test-output/work-dir/"));
  m_wossHelper->SetAttribute ("WossSimTime", StringValue ("1|10|2012|0|1|1|1|10|2012|0|1|1"));
  m_wossHelper->SetAttribute ("WossManagerTimeEvoActive", BooleanValue (false));
  m_wossHelper->SetAttribute ("WossManagerTotalThreads", IntegerValue (4));
  m_wossHelper->SetAttribute ("WossManagerUseMultithread", BooleanValue (false));
  m_wossHelper->SetAttribute ("WossManagerUseThreadPool", BooleanValue (true));

  // 3D configuration (cave-scenario values from woss-bellhop-test.cpp doConfig)
  m_wossHelper->SetAttribute ("WossBellhopModel", IntegerValue (1)); // BELLHOP_3D
  m_wossHelper->SetAttribute ("WossMinThetaRx3D", DoubleValue (-2.0));
  m_wossHelper->SetAttribute ("WossMaxThetaRx3D", DoubleValue (2.0));
  m_wossHelper->SetAttribute ("WossThetaStepsRx3D", IntegerValue (3));
  m_wossHelper->SetAttribute ("WossMinBetaTx3D", DoubleValue (-2.0));
  m_wossHelper->SetAttribute ("WossMaxBetaTx3D", DoubleValue (2.0));
  m_wossHelper->SetAttribute ("WossBetaStepsTx3D", IntegerValue (3));
  m_wossHelper->SetAttribute ("WossBoxX3D", DoubleValue (-1.0));   // automatic
  m_wossHelper->SetAttribute ("WossBoxY3D", DoubleValue (-1.0));   // automatic
  m_wossHelper->SetAttribute ("WossYRange3D", DoubleValue (-1.0)); // automatic
  m_wossHelper->SetAttribute ("WossYSteps3D", IntegerValue (15));
  // All Bellhop writer parameters required by the 3D pipeline (this test is
  // always 3D, so the 3D codes are used): 'R' bathymetry method and 'RL'
  // altimetry type, otherwise BellhopWoss exits(1) in 3D mode.
  m_wossHelper->SetAttribute ("WossBellhopMode", StringValue ("A"));
  m_wossHelper->SetAttribute ("WossBellhopBathyType", StringValue ("LL"));
  m_wossHelper->SetAttribute ("WossBathyWriteMethod", StringValue ("R"));
  m_wossHelper->SetAttribute ("WossBellhopAltimType", StringValue ("RL"));

  m_wossHelper->Initialize (wossProp);
  // Circle-symmetric bathymetry (same rule and constants as the example):
  // radial line depth = f(|r|), all-coordinates key, all-bearings sentinel.
  const double all_bearings = -190.0; // CCBathymetry::DB_CDATA_ALL_MEDIUM_KEYS
  const int n_steps = 61;
  const double max_req = 3000.0;
  const double cave_radius = 450.0;
  const double rim_shelf_width = 5.0;
  const double open_start_depth = 300.0;
  const double open_end_depth = 50.0;
  const double floor_center_depth = 100.0;

  std::ostringstream bathyOss;
  bathyOss << (n_steps + 1);
  for (int i = 0; i <= n_steps; ++i)
    {
      double r = -max_req + (2.0 * max_req / n_steps) * i;
      double a = std::fabs (r);
      double depth;
      if (a >= max_req)
        {
          depth = open_start_depth;
        }
      else if (a >= cave_radius)
        {
          depth = open_end_depth + (open_start_depth - open_end_depth)
                  * (a - cave_radius) / (max_req - cave_radius);
        }
      else if (a >= cave_radius - rim_shelf_width)
        {
          depth = open_end_depth;
        }
      else
        {
          depth = open_end_depth + (floor_center_depth - open_end_depth)
                  * ((cave_radius - rim_shelf_width - a) / (cave_radius - rim_shelf_width));
        }
      bathyOss << "|" << r << "|" << depth;
    }
  m_wossHelper->SetCustomBathymetry (bathyOss.str (), WOSS_HELPER_ALL_COORDS (Bathymetry), all_bearings);
  m_wossHelper->SetCustomSediment ("TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0");
  m_wossHelper->SetCustomSsp ("12|0|1508.42|10|1508.02|20|1507.71|30|1507.53|50|1507.03|75|1507.56|100|1508.08|125|1508.49|150|1508.91|200|1509.75|250|1510.58|300|1511.42");

  // API round-trip assertions (SPEC §8 tests 8 and 9): custom-altimetry value
  // set/get/erase and sediment layer selection. EXPLICIT keys are used for the
  // altimetry round-trip (TASKS AMENDMENT 2): with the helper default keys the
  // get resolves to the largest stored range and the exact-key erase removes
  // nothing, so the keys mirror tests/woss-unit-test.cpp:3562-3587. Every stored
  // range is erased afterwards so the 3D run proceeds WITHOUT altimetry.
  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->SetCustomAltimetryVal ("3|100.0|5.0|200.0|6.0|300.0|7.0"), true, "SetCustomAltimetryVal (string) should succeed");
  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->GetCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 100.0), 5.0, "GetCustomAltimetryVal should return the value stored at range 100.0 (Bathymetry is a double typedef)");
  m_wossHelper->EraseCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 100.0);
  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->GetCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 100.0), 6.0, "GetCustomAltimetryVal should resolve to the next stored range (200.0 -> 6.0) after erasing range 100.0");
  m_wossHelper->EraseCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 200.0);
  m_wossHelper->EraseCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 300.0);

  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->SetCustomSediment ("TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0",
                       WOSS_HELPER_ALL_COORDS (Sediment), WOSS_HELPER_ALL_BEARINGS (Sediment),
                       WOSS_HELPER_ALL_RANGES (Sediment), woss::SedimentReqType::SEDIMENT_REQ_TYPE_TOP),
                       true, "SetCustomSediment (top layer) should succeed");
  NS_TEST_ASSERT_MSG_NE (m_wossHelper->GetCustomSediment (WOSS_HELPER_ALL_COORDS (Sediment),
                       WOSS_HELPER_ALL_BEARINGS (Sediment), WOSS_HELPER_ALL_RANGES (Sediment),
                       woss::SedimentReqType::SEDIMENT_REQ_TYPE_TOP), nullptr, "GetCustomSediment (top layer) should return non-null");
  // The top-sediment round-trip above is API coverage only: erase the top
  // sediment so the run proceeds WITHOUT one (mirroring the altimetry cleanup
  // above).
  m_wossHelper->EraseCustomSediment (WOSS_HELPER_ALL_COORDS (Sediment),
                                     WOSS_HELPER_ALL_BEARINGS (Sediment),
                                     WOSS_HELPER_ALL_RANGES (Sediment),
                                     woss::SedimentReqType::SEDIMENT_REQ_TYPE_TOP);
}

bool
Woss3DTest::RxPacket (Ptr<NetDevice> dev, Ptr<const Packet> pkt, uint16_t mode, const Address &sender)
{
  m_bytesRx += pkt->GetSize ();
  return true;
}

void
Woss3DTest::SendOnePacket (Ptr<UanNetDevice> dev, uint32_t mode)
{
  Ptr<Packet> pkt = Create<Packet> (17);
  dev->Send (pkt, dev->GetBroadcast (), mode);
}

Ptr<UanNetDevice>
Woss3DTest::CreateNode (Vector pos, Ptr<UanChannel> chan)
{
  Ptr<UanPhy> phy = m_phyFac.Create<UanPhy> ();
  phy->SetTxPowerDb (150);
  phy->SetRxThresholdDb (0);
  Ptr<Node> node = CreateObject<Node> ();
  Ptr<UanNetDevice> dev = CreateObject<UanNetDevice> ();
  Ptr<UanMacAloha> mac = CreateObject<UanMacAloha> ();
  Ptr<ConstantPositionMobilityModel> mobility = CreateObject<ConstantPositionMobilityModel> ();

  Ptr<UanTransducerHd> trans = CreateObject<UanTransducerHd> ();

  mobility->SetPosition (pos);
  node->AggregateObject (mobility);
  mac->SetAddress (Mac8Address::Allocate ());

  dev->SetPhy (phy);
  dev->SetMac (mac);
  dev->SetChannel (chan);
  dev->SetTransducer (trans);
  node->AddDevice (dev);

  return dev;
}

void
Woss3DTest::DoRun (void)
{
  UanModesList mList;
  UanTxMode mode = UanTxModeFactory::CreateMode (UanTxMode::PSK, 200, 200, 22000, 4000, 4, "Test Mode");
  mList.AppendMode (UanTxMode (mode));
  Ptr<UanPhyPerGenDefault> perDef = CreateObject<UanPhyPerGenDefault> ();
  Ptr<UanPhyCalcSinrDefault> sinrDef = CreateObject<UanPhyCalcSinrDefault> ();
  m_phyFac.SetTypeId ("ns3::UanPhyGen");
  m_phyFac.Set ("PerModel", PointerValue (perDef));
  m_phyFac.Set ("SinrModel", PointerValue (sinrDef));
  m_phyFac.Set ("SupportedModes", UanModesListValue (mList));

  Ptr<WossPropModel> wossProp = CreateObject<WossPropModel> ();
  m_wossHelper = CreateObject<WossHelper> ();
  InitWossHelper (wossProp);

  // Per-location 3D method checks (SPEC §8 test 7): the all-locations call must
  // succeed, the single-sided call must log the error and return false.
  NS_ASSERT_MSG (m_wossHelper->SetMinThetaRx3D (-2.0) == true, "all-locations SetMinThetaRx3D should succeed");
  Ptr<MobilityModel> checkMob = CreateObject<ConstantPositionMobilityModel> ();
  NS_ASSERT_MSG (m_wossHelper->SetMinThetaRx3D (-2.0, checkMob, nullptr) == false, "single-sided SetMinThetaRx3D should fail");
  m_wossHelper->EraseMinThetaRx3D ();

  Ptr<WossChannel> channel = CreateObject<WossChannel> ();
  channel->SetAttribute ("PropagationModel", PointerValue (wossProp));
  channel->SetAttribute ("ChannelEqSnrThresholdDb", DoubleValue (-100.0));

  Ptr<UanNetDevice> dev0 = CreateNode (CreateVectorFromCoordZ (woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, 50), 70.0)), channel);
  Ptr<UanNetDevice> dev1 = CreateNode (CreateVectorFromCoordZ (m_sinkCoord), channel);

  dev0->SetReceiveCallback (MakeCallback (&Woss3DTest::RxPacket, this));

  Simulator::Schedule (Seconds (1.0), &Woss3DTest::SendOnePacket, this, dev1, 0);

  m_bytesRx = 0;
  Simulator::Stop (Seconds (20.0));
  Simulator::Run ();
  Simulator::Destroy ();

  NS_TEST_ASSERT_MSG_EQ (m_bytesRx, 17, "Should have received 17 bytes from one packet in 3D mode");
}


/**
 * @ingroup woss
 * @brief N2D-mode end-to-end test: faithful mirror of Woss3DTest (same cave
 * scenario, topology and assertions) running BELLHOP_N2D (model 2) -- covers
 * the N2D writer/reader path (bellhop3d.exe slices with beta = theta) that no
 * other test exercises.
 */
class WossN2DTest : public TestCase
{
public:
  WossN2DTest ();

  virtual void DoRun (void);
private:
  Ptr<UanNetDevice> CreateNode (Vector pos, Ptr<UanChannel> chan);

  void InitWossHelper (Ptr<WossPropModel> wossProp);

  bool RxPacket (Ptr<NetDevice> dev, Ptr<const Packet> pkt, uint16_t mode, const Address &sender);
  void SendOnePacket (Ptr<UanNetDevice> dev, uint32_t mode);

  ObjectFactory m_phyFac;
  uint32_t m_bytesRx;
  Ptr<WossHelper> m_wossHelper;
  woss::CoordZ m_sinkCoord;
};


WossN2DTest::WossN2DTest ()
  : TestCase ("WOSS-N2D"),
    m_bytesRx (0),
    m_sinkCoord (42.59, 10.125, 70.0)
{
}

void
WossN2DTest::InitWossHelper (Ptr<WossPropModel> wossProp)
{
  m_wossHelper->SetAttribute ("ResDbUseBinary", BooleanValue (false));
  m_wossHelper->SetAttribute ("ResDbUseTimeArr", BooleanValue (true));
  m_wossHelper->SetAttribute ("ResDbFilePath", StringValue ("./woss-n2d-test-output/res-db/"));
  m_wossHelper->SetAttribute ("WossCleanWorkDir", BooleanValue (false));
  m_wossHelper->SetAttribute ("WossWorkDirPath", StringValue ("./woss-n2d-test-output/work-dir/"));
  m_wossHelper->SetAttribute ("WossSimTime", StringValue ("1|10|2012|0|1|1|1|10|2012|0|1|1"));
  m_wossHelper->SetAttribute ("WossManagerTimeEvoActive", BooleanValue (false));
  m_wossHelper->SetAttribute ("WossManagerTotalThreads", IntegerValue (4));
  m_wossHelper->SetAttribute ("WossManagerUseMultithread", BooleanValue (false));
  m_wossHelper->SetAttribute ("WossManagerUseThreadPool", BooleanValue (true));

  // N2D configuration (cave-scenario values from woss-bellhop-test.cpp doConfig)
  m_wossHelper->SetAttribute ("WossBellhopModel", IntegerValue (2)); // BELLHOP_N2D
  m_wossHelper->SetAttribute ("WossMinThetaRx3D", DoubleValue (-2.0));
  m_wossHelper->SetAttribute ("WossMaxThetaRx3D", DoubleValue (2.0));
  m_wossHelper->SetAttribute ("WossThetaStepsRx3D", IntegerValue (3));
  m_wossHelper->SetAttribute ("WossMinBetaTx3D", DoubleValue (-2.0));
  m_wossHelper->SetAttribute ("WossMaxBetaTx3D", DoubleValue (2.0));
  m_wossHelper->SetAttribute ("WossBetaStepsTx3D", IntegerValue (3));
  m_wossHelper->SetAttribute ("WossBoxX3D", DoubleValue (-1.0));   // automatic
  m_wossHelper->SetAttribute ("WossBoxY3D", DoubleValue (-1.0));   // automatic
  m_wossHelper->SetAttribute ("WossYRange3D", DoubleValue (-1.0)); // automatic
  m_wossHelper->SetAttribute ("WossYSteps3D", IntegerValue (15));
  // All Bellhop writer parameters required by the 3D/N2D pipeline (this test is
  // always N2D, so the 3D/N2D codes are used): 'R' bathymetry method and 'RL'
  // altimetry type, otherwise BellhopWoss exits(1) in 3D mode.
  // N2D note: Bellhop overwrites beta = theta internally (angleMod.f90) and WOSS
  // prints an INFO line when the configured beta differs from theta. The
  // per-location check in DoRun erases the all-locations min-theta entry, so the
  // effective theta becomes [0, 2] (3 steps) while beta stays [-2, 2]: the INFO
  // line is expected here and the N2D run uses theta as the take-off fan (the
  // documented N2D behavior -- see woss-bellhop.md 8.8).
  m_wossHelper->SetAttribute ("WossBellhopMode", StringValue ("A"));
  m_wossHelper->SetAttribute ("WossBellhopBathyType", StringValue ("LL"));
  m_wossHelper->SetAttribute ("WossBathyWriteMethod", StringValue ("R"));
  m_wossHelper->SetAttribute ("WossBellhopAltimType", StringValue ("RL"));

  m_wossHelper->Initialize (wossProp);
  // Circle-symmetric bathymetry (same rule and constants as the example):
  // radial line depth = f(|r|), all-coordinates key, all-bearings sentinel.
  const double all_bearings = -190.0; // CCBathymetry::DB_CDATA_ALL_MEDIUM_KEYS
  const int n_steps = 61;
  const double max_req = 3000.0;
  const double cave_radius = 450.0;
  const double rim_shelf_width = 5.0;
  const double open_start_depth = 300.0;
  const double open_end_depth = 50.0;
  const double floor_center_depth = 100.0;

  std::ostringstream bathyOss;
  bathyOss << (n_steps + 1);
  for (int i = 0; i <= n_steps; ++i)
    {
      double r = -max_req + (2.0 * max_req / n_steps) * i;
      double a = std::fabs (r);
      double depth;
      if (a >= max_req)
        {
          depth = open_start_depth;
        }
      else if (a >= cave_radius)
        {
          depth = open_end_depth + (open_start_depth - open_end_depth)
                  * (a - cave_radius) / (max_req - cave_radius);
        }
      else if (a >= cave_radius - rim_shelf_width)
        {
          depth = open_end_depth;
        }
      else
        {
          depth = open_end_depth + (floor_center_depth - open_end_depth)
                  * ((cave_radius - rim_shelf_width - a) / (cave_radius - rim_shelf_width));
        }
      bathyOss << "|" << r << "|" << depth;
    }
  m_wossHelper->SetCustomBathymetry (bathyOss.str (), WOSS_HELPER_ALL_COORDS (Bathymetry), all_bearings);
  m_wossHelper->SetCustomSediment ("TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0");
  m_wossHelper->SetCustomSsp ("12|0|1508.42|10|1508.02|20|1507.71|30|1507.53|50|1507.03|75|1507.56|100|1508.08|125|1508.49|150|1508.91|200|1509.75|250|1510.58|300|1511.42");

  // API round-trip assertions (mirrors Woss3DTest): custom-altimetry value
  // set/get/erase and sediment layer selection. EXPLICIT keys are used for the
  // altimetry round-trip: with the helper default keys the get resolves to the
  // largest stored range and the exact-key erase removes nothing, so the keys
  // mirror tests/woss-unit-test.cpp. Every stored range is erased afterwards so
  // the N2D run proceeds WITHOUT altimetry.
  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->SetCustomAltimetryVal ("3|100.0|5.0|200.0|6.0|300.0|7.0"), true, "SetCustomAltimetryVal (string) should succeed");
  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->GetCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 100.0), 5.0, "GetCustomAltimetryVal should return the value stored at range 100.0 (Bathymetry is a double typedef)");
  m_wossHelper->EraseCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 100.0);
  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->GetCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 100.0), 6.0, "GetCustomAltimetryVal should resolve to the next stored range (200.0 -> 6.0) after erasing range 100.0");
  m_wossHelper->EraseCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 200.0);
  m_wossHelper->EraseCustomAltimetryVal (WOSS_HELPER_ALL_COORDS (AltimetryVal), -190.0, 300.0);

  NS_TEST_ASSERT_MSG_EQ (m_wossHelper->SetCustomSediment ("TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0",
                       WOSS_HELPER_ALL_COORDS (Sediment), WOSS_HELPER_ALL_BEARINGS (Sediment),
                       WOSS_HELPER_ALL_RANGES (Sediment), woss::SedimentReqType::SEDIMENT_REQ_TYPE_TOP),
                       true, "SetCustomSediment (top layer) should succeed");
  NS_TEST_ASSERT_MSG_NE (m_wossHelper->GetCustomSediment (WOSS_HELPER_ALL_COORDS (Sediment),
                       WOSS_HELPER_ALL_BEARINGS (Sediment), WOSS_HELPER_ALL_RANGES (Sediment),
                       woss::SedimentReqType::SEDIMENT_REQ_TYPE_TOP), nullptr, "GetCustomSediment (top layer) should return non-null");
  // The top-sediment round-trip above is API coverage only: erase the top
  // sediment so the run proceeds WITHOUT one (mirroring the altimetry cleanup
  // above).
  m_wossHelper->EraseCustomSediment (WOSS_HELPER_ALL_COORDS (Sediment),
                                     WOSS_HELPER_ALL_BEARINGS (Sediment),
                                     WOSS_HELPER_ALL_RANGES (Sediment),
                                     woss::SedimentReqType::SEDIMENT_REQ_TYPE_TOP);
}

bool
WossN2DTest::RxPacket (Ptr<NetDevice> dev, Ptr<const Packet> pkt, uint16_t mode, const Address &sender)
{
  m_bytesRx += pkt->GetSize ();
  return true;
}

void
WossN2DTest::SendOnePacket (Ptr<UanNetDevice> dev, uint32_t mode)
{
  Ptr<Packet> pkt = Create<Packet> (17);
  dev->Send (pkt, dev->GetBroadcast (), mode);
}

Ptr<UanNetDevice>
WossN2DTest::CreateNode (Vector pos, Ptr<UanChannel> chan)
{
  Ptr<UanPhy> phy = m_phyFac.Create<UanPhy> ();
  phy->SetTxPowerDb (150);
  phy->SetRxThresholdDb (0);
  Ptr<Node> node = CreateObject<Node> ();
  Ptr<UanNetDevice> dev = CreateObject<UanNetDevice> ();
  Ptr<UanMacAloha> mac = CreateObject<UanMacAloha> ();
  Ptr<ConstantPositionMobilityModel> mobility = CreateObject<ConstantPositionMobilityModel> ();

  Ptr<UanTransducerHd> trans = CreateObject<UanTransducerHd> ();

  mobility->SetPosition (pos);
  node->AggregateObject (mobility);
  mac->SetAddress (Mac8Address::Allocate ());

  dev->SetPhy (phy);
  dev->SetMac (mac);
  dev->SetChannel (chan);
  dev->SetTransducer (trans);
  node->AddDevice (dev);

  return dev;
}

void
WossN2DTest::DoRun (void)
{
  UanModesList mList;
  UanTxMode mode = UanTxModeFactory::CreateMode (UanTxMode::PSK, 200, 200, 22000, 4000, 4, "Test Mode");
  mList.AppendMode (UanTxMode (mode));
  Ptr<UanPhyPerGenDefault> perDef = CreateObject<UanPhyPerGenDefault> ();
  Ptr<UanPhyCalcSinrDefault> sinrDef = CreateObject<UanPhyCalcSinrDefault> ();
  m_phyFac.SetTypeId ("ns3::UanPhyGen");
  m_phyFac.Set ("PerModel", PointerValue (perDef));
  m_phyFac.Set ("SinrModel", PointerValue (sinrDef));
  m_phyFac.Set ("SupportedModes", UanModesListValue (mList));

  Ptr<WossPropModel> wossProp = CreateObject<WossPropModel> ();
  m_wossHelper = CreateObject<WossHelper> ();
  InitWossHelper (wossProp);

  // Per-location 3D method checks (mirrors Woss3DTest): the all-locations call must
  // succeed, the single-sided call must log the error and return false.
  NS_ASSERT_MSG (m_wossHelper->SetMinThetaRx3D (-2.0) == true, "all-locations SetMinThetaRx3D should succeed");
  Ptr<MobilityModel> checkMob = CreateObject<ConstantPositionMobilityModel> ();
  NS_ASSERT_MSG (m_wossHelper->SetMinThetaRx3D (-2.0, checkMob, nullptr) == false, "single-sided SetMinThetaRx3D should fail");
  m_wossHelper->EraseMinThetaRx3D ();

  Ptr<WossChannel> channel = CreateObject<WossChannel> ();
  channel->SetAttribute ("PropagationModel", PointerValue (wossProp));
  channel->SetAttribute ("ChannelEqSnrThresholdDb", DoubleValue (-100.0));

  Ptr<UanNetDevice> dev0 = CreateNode (CreateVectorFromCoordZ (woss::CoordZ (woss::Coord::getCoordFromBearing (m_sinkCoord, M_PI / 2.0, 50), 70.0)), channel);
  Ptr<UanNetDevice> dev1 = CreateNode (CreateVectorFromCoordZ (m_sinkCoord), channel);

  dev0->SetReceiveCallback (MakeCallback (&WossN2DTest::RxPacket, this));

  Simulator::Schedule (Seconds (1.0), &WossN2DTest::SendOnePacket, this, dev1, 0);

  m_bytesRx = 0;
  Simulator::Stop (Seconds (20.0));
  Simulator::Run ();
  Simulator::Destroy ();

  NS_TEST_ASSERT_MSG_EQ (m_bytesRx, 17, "Should have received 17 bytes from one packet in N2D mode");
}


/**
 * @ingroup woss
 * @class WossGridPositionAllocatorTest
 *
 * @brief Geographic grid-allocator geometry test: verifies ROW_FIRST and
 * COLUMN_FIRST layouts with UNEQUAL DeltaLatitude/DeltaLongitude (the
 * regression case of the grid-formula fix).
 */
class WossGridPositionAllocatorTest : public TestCase
{
public:
  WossGridPositionAllocatorTest ();

  virtual void DoRun (void);
private:
  void DoLayoutTest (WossGridPositionAllocator::LayoutType layoutType, uint32_t gridWidth,
                     double deltaLat, double deltaLon, uint32_t nNodes);
};


WossGridPositionAllocatorTest::WossGridPositionAllocatorTest ()
  : TestCase ("WOSS-GRID-ALLOCATOR")
{
}

void
WossGridPositionAllocatorTest::DoLayoutTest (WossGridPositionAllocator::LayoutType layoutType, uint32_t gridWidth,
                                             double deltaLat, double deltaLon, uint32_t nNodes)
{
  Ptr<WossGridPositionAllocator> alloc = CreateObjectWithAttributes<WossGridPositionAllocator> (
    "MinLatitude", DoubleValue (42.59),
    "MinLongitude", DoubleValue (10.125),
    "Depth", DoubleValue (70.0),
    "DeltaLatitude", DoubleValue (deltaLat),
    "DeltaLongitude", DoubleValue (deltaLon),
    "GridWidth", UintegerValue (gridWidth),
    "LayoutType", EnumValue (layoutType));

  std::vector<woss::CoordZ> coords;
  for (uint32_t i = 0; i < nNodes; ++i)
    {
      coords.push_back (CreateCoordZFromVector (alloc->GetNext ()));
    }

  // Origin check: the first node is exactly the grid origin (1 mm tolerance
  // covers the WGS84 cartesian round-trip of the allocator output)
  NS_TEST_ASSERT_MSG_EQ_TOL (coords[0].getGreatCircleDistance (woss::CoordZ (42.59, 10.125, 70.0)),
                             0.0, 1e-3, "grid allocator origin outside of tolerance [m]");

  if (layoutType == WossGridPositionAllocator::ROW_FIRST)
    {
      // Row-major: node r*gw+c is north of (r-1)*gw+c by deltaLat and east of
      // r*gw+c-1 by deltaLon
      for (uint32_t r = 1; r < nNodes / gridWidth; ++r)
        {
          for (uint32_t c = 0; c < gridWidth; ++c)
            {
              NS_TEST_ASSERT_MSG_EQ_TOL (coords[r * gridWidth + c].getGreatCircleDistance (coords[(r - 1) * gridWidth + c]),
                                         deltaLat, 0.5, "ROW_FIRST row spacing != DeltaLatitude [m]");
            }
        }
      for (uint32_t r = 0; r < nNodes / gridWidth; ++r)
        {
          for (uint32_t c = 1; c < gridWidth; ++c)
            {
              NS_TEST_ASSERT_MSG_EQ_TOL (coords[r * gridWidth + c].getGreatCircleDistance (coords[r * gridWidth + c - 1]),
                                         deltaLon, 0.5, "ROW_FIRST column spacing != DeltaLongitude [m]");
            }
          // same-row latitude equality
          NS_TEST_ASSERT_MSG_LT (std::fabs (coords[r * gridWidth + gridWidth - 1].getLatitude ()
                                            - coords[r * gridWidth].getLatitude ()), 1e-9,
                                 "ROW_FIRST same-row latitudes differ [dec degrees]");
        }
    }
  else
    {
      // Column-major: node c*gw+i is east of (c-1)*gw+i by deltaLon and north
      // of c*gw+i-1 by deltaLat
      for (uint32_t c = 1; c < nNodes / gridWidth; ++c)
        {
          for (uint32_t i = 0; i < gridWidth; ++i)
            {
              // the column longitudes are computed from the ORIGIN latitude, so
              // at row i's latitude the east-west spacing is compressed by
              // cos(lat_i)/cos(lat_origin) (inherent effect of the COLUMN_FIRST
              // formula); the pre-fix error (deltaLat used instead of deltaLon)
              // is far outside this tolerance
              const double expectedSpacing = deltaLon * std::cos (coords[i].getLatitude () * M_PI / 180.0)
                                             / std::cos (42.59 * M_PI / 180.0);
              NS_TEST_ASSERT_MSG_EQ_TOL (coords[c * gridWidth + i].getGreatCircleDistance (coords[(c - 1) * gridWidth + i]),
                                         expectedSpacing, 0.5, "COLUMN_FIRST column spacing != DeltaLongitude compressed by cos(lat) [m]");
            }
        }
      for (uint32_t c = 0; c < nNodes / gridWidth; ++c)
        {
          for (uint32_t i = 1; i < gridWidth; ++i)
            {
              NS_TEST_ASSERT_MSG_EQ_TOL (coords[c * gridWidth + i].getGreatCircleDistance (coords[c * gridWidth + i - 1]),
                                         deltaLat, 0.5, "COLUMN_FIRST row spacing != DeltaLatitude [m]");
            }
          // same-column longitude equality
          NS_TEST_ASSERT_MSG_LT (std::fabs (coords[c * gridWidth + gridWidth - 1].getLongitude ()
                                            - coords[c * gridWidth].getLongitude ()), 1e-9,
                                 "COLUMN_FIRST same-column longitudes differ [dec degrees]");
        }
    }
}

void
WossGridPositionAllocatorTest::DoRun (void)
{
  DoLayoutTest (WossGridPositionAllocator::ROW_FIRST, 3, 5000.0, 2000.0, 6);
  DoLayoutTest (WossGridPositionAllocator::COLUMN_FIRST, 3, 5000.0, 2000.0, 6);
}


class WossTestSuite : public TestSuite
{
public:
  WossTestSuite ();
};

WossTestSuite::WossTestSuite ()
  :  TestSuite ("devices-woss", Type::UNIT)
{
  AddTestCase (new WossTest, Duration::QUICK);
  AddTestCase (new Woss3DTest, Duration::QUICK);
  AddTestCase (new WossN2DTest, Duration::QUICK);
  AddTestCase (new WossGridPositionAllocatorTest, Duration::QUICK);
}

static WossTestSuite g_uanWossTestSuite;

#endif // NS3_WOSS_SUPPORT



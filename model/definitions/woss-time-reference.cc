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
 * @file woss-time-reference.cc
 * @brief Implementation of the WossTimeReference class
 */

#ifdef NS3_WOSS_SUPPORT

#include <ns3/simulator.h>
#include "woss-time-reference.h"


namespace ns3 {

double
WossTimeReference::getTimeReference () const
{
  return Simulator::Now ().GetSeconds ();
}

std::unique_ptr<woss::TimeReference>
WossTimeReference::clone () const
{
  return std::make_unique< WossTimeReference > (*this);
}

}

#endif /* NS3_WOSS_SUPPORT */

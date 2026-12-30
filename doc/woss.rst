WOSS Integration Framework
--------------------------

WOSS is a multi-threaded C++ framework that permits the integration of any existing underwater channel simulator
that expects environmental data as input and provides as output a channel realization.
Currently, WOSS integrates the Bellhop [1]_ ray-tracing program.
Thanks to its automation the user only has to specify the location in the world and the time
where the simulation should take place.
This is done by setting the simulated date and the wanted latitude and longitude of every node involved.
The simulator automatically handles the rest (see [2]_ and its technical description [3]_).
WOSS has been already integrated in NS-Miracle [4]_ a popular |ns2| extension developed at University of Padua, Italy.

Model Description
*****************

The source code for the WOSS NS3 Integration Framework lives in the directory
``src/woss-ns3/``

The WOSS NS3 Integration Framework is composed of two main parts:

* the wrapper classes, located in ``src/woss-ns3/model/definitions`` containing all the wrappers needed by
  the WOSS framework in order to be fully integrated into the host network simulator. These classes enable
  the WOSS framework to use the host's model of time, random generator, mobility, spatial coordinates etc...

* the UAN related classes, used to embed the WOSS framework within the UAN framework
  (channel, propagation, Power Delay Profile representation etc..)


License
*******

WOSS and WOSS NS3 Integration Framework are licensed under the GPLv2 license.



Design
======

WOSS NS3 Propagation Model
##########################
the ``ns3::WossPropModel`` interface extends the API defined in ``ns3::UanPropModel``.
The propagation model provide a power delay profile (PDP) and pathloss
information.  The PDP is retrieved using the ``GetPdpVector`` method which returns type ``ns3::UanPdpVector``
which is a c++ vector of ``ns3::UanPdp``. This new function exploits the multithreaded capability
of the WOSS framework, thus allowing the concurrent simulation of all the acoustic channels between
the given transmitter node and receiver nodes.
the ``GetDelay`` function computes the acoustic propagation delay between two geographical coordinates
``woss::CoordZ``. The delay represents the first channel tap that exceeds the input SNR threshold.

WOSS NS3 3D Bellhop support
###########################
Since the WOSS 3.0.0 port, the module can run Bellhop in true 3D or N×2D mode in addition to the classic 2D mode, selected through the ``WossBellhopModel`` attribute (``0`` = 2D, the default, ``1`` = true 3D with horizontal refraction, ``2`` = N×2D, one 2D slice per receiver bearing). In 3D/N×2D modes WOSS always invokes the ``bellhop3d.exe`` binary — the name is forced internally and ``WossBellhopBinName`` is ignored there — so that binary must be on the ``$PATH``.

The 3D geometry is configured through the attributes ``WossMinThetaRx3D``, ``WossMaxThetaRx3D``, ``WossThetaStepsRx3D`` (receiver bearing fan), ``WossMinBetaTx3D``, ``WossMaxBetaTx3D``, ``WossBetaStepsTx3D`` (transmitter bearing take-off) and ``WossBoxX3D``, ``WossBoxY3D``, ``WossYRange3D``, ``WossYSteps3D`` (grid box). The 3D pipeline also requires mode-dependent writer parameters: ``WossBellhopMode`` = "A" (TimeArr ASCII output), ``WossBellhopBathyType`` = "LL", bathymetry write method "R" in 3D ("D" in 2D) and altimetry type "RL" in 3D ("LL" in 2D in the example: long format, which writes the per-range top sediments into the .ati file), as documented in the comment of ``examples/woss-aloha-example.cc``.

A typical 3D configuration, taken from ``examples/woss-aloha-example.cc`` (the ``BellhopModel`` command line parameter selects the mode; the example defaults to 3D):

::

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

WOSS NS3 position allocators
############################

the WOSS NS3 Integration Framework extends the standard |ns3| position allocators in order to work with geographical
coordinates ``woss::CoordZ``:

#. ``ns3::WossListPositionAllocator`` - list allocator

#. ``ns3::WossGridPositionAllocator`` - grid allocator

#. ``ns3::WossRandomRectanglePositionAllocator`` - random 2D rectangle allocator

#. ``ns3::WossRandomBoxPositionAllocator`` - random 3D box allocator

#. ``ns3::WossRandomDiscPositionAllocator`` - random disc allocator

#. ``ns3::WossUniformDiscPositionAllocator`` - uniform disc allocator

WOSS NS3 mobility models
########################

The ``ns3::WossWaypointMobilityModel`` extends the ``ns3::WaypointMobilityModel`` allowing the user to
use geographical coordinates

How to Install
==============
#. install Bellhop [1]_ and put the binary path in the ``$PATH`` environment;
#. for 3D / N×2D simulations also make sure the 3D Bellhop binary ``bellhop3d.exe`` is on the ``$PATH`` (it is built by the Acoustic Toolbox 3D Bellhop program); WOSS forces this exact name in 3D modes;
#. install the NetCDF legacy or NetCDF4 + HDF5 [6]_ libraries if you want to use the WOSS environmental databases;
#. install WOSS, with multithread support (mandatory). |ns2| and Ns-Miracle [4]_ support are optional.
   NetCDF support must be installed depending on previous step.
#. for more info on the previous step please see [7]_
#. clone this repository into the ``<ns3-dir>/src/`` path
#. example of installation with CMake and NetCDF4:
   ``CXXFLAGS="-Wno-unused-variable" ./ns3 configure --enable-examples --enable-tests -- -DNS3_WITH_WOSS_SOURCE=<woss_source_path> -DNS3_WITH_WOSS_LIBRARY=<woss_lib_path> -DNS3_WITH_NETCDF4_INSTALL=<netcdf4_and_hdf5_installed_path>``
#. run ``./ns3 build``
#. example of installation with waf and NetCDF4 (obsolete):
   ``./waf configure --with-woss-source=<woss_source_path> --with-woss-library=<woss_lib_path> --with-netcdf4-install=<netcdf4_and_hdf5_installed_path> CXXFLAGS="-Wall -Werror -Wno-unused-variable``
#. ``./waf build``
#. for info on how to install all the required libraries with the suggested paths, please check [7]_


Future Work
===========

Extend the framework in order to use the WOSS acoustic transducer simulation in order to compute realistic
power consumption in both transmitting and receiving phases.

References
==========

.. [1] Bellhop source code, URL: http://oalib.hlsresearch.com/AcousticsToolbox/
.. [2] P. Casari, C. Tapparello, F. Guerra, F. Favaro, I. Calabrese, G. Toso, S. Azad, R. Masiero, M. Zorzi; LOTT, R.; Open-source Suites for Underwater Networking: WOSS and DESERT Underwater, URL: https://woss.dei.unipd.it/wp-content/uploads/2023/08/Casari_IEEE_Network_2013_uw_opensource_Final.pdf
.. [3] WOSS Technical Description, URL: https://woss.dei.unipd.it/woss/doc/html/index.html
.. [4] NS-Miracle source code, URL: https://nsmiracle.dei.unipd.it/
.. [5] University of Padua list of publications on Underwater acoustic Networks; URL: https://signet.dei.unipd.it/underwater/
.. [6] NetCDF library, URL: http://www.unidata.ucar.edu/downloads/netcdf/index.jsp
.. [7] WOSS installation how-to, URL: https://woss.dei.unipd.it/woss/doc/html/md_INSTALL.html
.. [8] WOSS multithreading guide, URL: https://woss.dei.unipd.it/woss/doc/html/md_MULTITHREAD.html

Usage
*****

The main way that users who write simulation scripts will typically
interact with the WOSS Framework is through the helper API and through
the publicly visible attributes of the model.

The helper API is defined in ``src/woss-ns3/helper/woss-helper.{cc,h}``

The example folder ``src/woss-ns3/examples/`` contain some basic code that shows how to set up and use the models.
further examples can be found into the Unit tests in ``src/woss-ns3/test/...cc``

Examples
========

An example of the Framework's usage can be found into the examples folder.

WOSS integration Example
########################

* ``woss-aloha-example``:
    We show how to use the WOSS NS3 helper, along with the introduced position allocators
    and waypoint mobility. We also show how to create a custom acoustic environment, by creating
    a bathymetrical grid and a custom sediment layer. Since the 3D port the example runs Bellhop in 3D by default (the ``BellhopModel`` command line parameter selects 0 = 2D, 1 = 3D, 2 = N×2D) and stores the TimeArr results in the result database under ``./woss-aloha-example-output/``.


Helpers
=======

In this section we give an overview of the available helpers and their behaviour.


WossHelper
##########

This helper:
* automatically configures and initializes all the ``woss::*`` related classes (debug, working directory, Bellhop configuration, simulation parameters etc...)
* configures the environmental databases, either by using custom defined within the simulation or by using the world wide databases provided by WOSS.

Attributes
==========

The ``WossHelper`` exposes the whole WOSS configuration through ns-3 attributes (82 in total, all registered in ``WossHelper::GetTypeId`` in ``helper/woss-helper.cc``; the defaults come from the ``WH_*`` macros at the top of that file). Physical quantities carry their units in square brackets.
**Random generator and result database**

======================= ======================== =======================================================================================================================================
Attribute               Type (default)           Description
======================= ======================== =======================================================================================================================================
``WossRandomGenStream`` ``IntegerValue (-1)``    int stream value for WOSS Uniform Random Generator
``ResDbCreatorDebug``   ``BooleanValue (false)`` A boolean that enables or disables the debug screen output of chosen ResDbCreator
``ResDbDebug``          ``BooleanValue (false)`` A boolean that enables or disables the debug screen output of chosen ResDb
``ResDbUseBinary``      ``BooleanValue (true)``  If true the ResDb will use its binary version, the ASCII one otherwise
``ResDbUseTimeArr``     ``BooleanValue (true)``  if true the ResDb will store the computed channels in their TimeArr form, in Pressure otherwise
``ResDbSpaceSampling``  ``DoubleValue (0.0)``    ResDb will use the given double as a space sampling radius
``ResDbFilePath``       ``StringValue ("")``     ResDb will write/read from this path (full path required)
``ResDbFileName``       ``StringValue ("")``     ResDb will write/read from this file. In scenarios with HIGH mobility, the ResDb shouldn't be used in order to avoid memory exhaustion.
======================= ======================== =======================================================================================================================================

**Sediment / SSP / bathymetry databases**

============================= ================================= ================================================================================================================================
Attribute                     Type (default)                    Description
============================= ================================= ================================================================================================================================
``SedimentDbCreatorDebug``    ``BooleanValue (false)``          A boolean that enables or disables the debug screen output of Sediment Db Creator
``SedimentDbDebug``           ``BooleanValue (false)``          A boolean that enables or disables the debug screen output of Sediment Db
``SedimentDbDeck41DbType``    ``IntegerValue (1), range [0,1]`` Sediment DECK41 Db Type: 0 = V1 data format, 1 = V2 data format
``SedimDbCoordFilePath``      ``StringValue ("")``              Sediment Db will read the coordinates database from this file (full path required)
``SedimDbMarsdenFilePath``    ``StringValue ("")``              Sediment Db will read the marsden square database from this file (full path required)
``SedimDbMarsdenOneFilePath`` ``StringValue ("")``              Sediment Db will read the marsden one square from this file (full path required)
``SspDbCreatorDebug``         ``BooleanValue (false)``          A boolean that enables or disables the debug screen output of SSP Db Creator
``SspDbDebug``                ``BooleanValue (false)``          A boolean that enables or disables the debug screen output of SSP Db
``SspDbCoordFilePath``        ``StringValue ("")``              SSP Db will read the WOA database from this file (full path required)
``SspDbWoaDbType``            ``IntegerValue (1), range [0,1]`` SSP WOA Db Type: 0 = 2005 Format Db, 1 = 2013 Format Db
``BathyDbCreatorDebug``       ``BooleanValue (false)``          A boolean that enables or disables the debug screen output of Bathymetry Db Creator
``BathyDbDebug``              ``BooleanValue (false)``          A boolean that enables or disables the debug screen output of Bathymetry Db
``BathyDbGebcoFormat``        ``IntegerValue (3), range [0,4]`` Sets up the GEBCO database format: 0 = 1D one minute, 1 = 1D 30 seconds, 2 = 2D one minute, 3 = 2D 30 seconds, 4 = 2D 15 seconds
``BathyDbCoordFilePath``      ``StringValue ("")``              Bathymetry Db will read the GEBCO database from this file (full path required)
============================= ================================= ================================================================================================================================

**WOSS creator / propagation configuration**

=============================== ========================================== ==========================================================================================================================================
Attribute                       Type (default)                             Description
=============================== ========================================== ==========================================================================================================================================
``WossDbManagerDebug``          ``BooleanValue (false)``                   A boolean that enables or disables the debug screen output of WossDbManager
``WossCreatorDebug``            ``BooleanValue (false)``                   A boolean that enables or disables the debug screen output of WossCreator
``WossDebug``                   ``BooleanValue (false)``                   A boolean that enables or disables the debug screen output of created Woss objects
``WossCleanWorkDir``            ``BooleanValue (false)``                   A boolean that enables or disables the removal of the working dir at the end of the simulation
``WossEvolutionTimeQuantum``    ``DoubleValue (-1.0)``                     the created WOSS objects will use the given double as a time evolution quantum [s]. Use -1.0 to disable the feature
``WossTotalRuns``               ``IntegerValue (2)``                       the created WOSS objects will run the simulation for the given uint value
``WossFrequencyStep``           ``DoubleValue (0.0)``                      the created WOSS objects will run the simulation at each frequency step [Hz]. Use 0.0 to disable the feature
``WossTotalRangeSteps``         ``IntegerValue (3000)``                    the created WOSS objects will divide each range by the given value
``WossTxMinDepthOffset``        ``DoubleValue (0.0)``                      the created WOSS objects will create a number of WossTotalTransmitters equally spaced in range \\|WossTxMaxDepthOffset-WossTxMinDepthOffset\\|
``WossTxMaxDepthOffset``        ``DoubleValue (0.0)``                      the created WOSS objects will create a number of WossTotalTransmitters equally spaced in range \\|WossTxMaxDepthOffset-WossTxMinDepthOffset\\|
``WossTotalTransmitters``       ``IntegerValue (1)``                       the created WOSS objects will create the given number of transmitter
``WossTotalRxDepths``           ``IntegerValue (2)``                       the created WOSS objects will place a receiver equally spaced in range \\|WossRxMaxDepthOffset - WossRxMinDepthOffset\\|
``WossRxMinDepthOffset``        ``DoubleValue (-0.1)``                     the created WOSS objects will create a number of WossTotalRxDepths rx equally spaced in range \\|WossRxMaxDepthOffset-WossRxMinDepthOffset\\|
``WossRxMaxDepthOffset``        ``DoubleValue (0.1)``                      the created WOSS objects will create a number of WossTotalRxDepths rx equally spaced in range \\|WossRxMaxDepthOffset-WossRxMinDepthOffset\\|
``WossTotalRxRanges``           ``IntegerValue (2)``                       the created WOSS objects will place a receiver equally spaced in range \\|WossRxMaxRangeOffset - WossRxMinRangeOffset\\|
``WossRxMinRangeOffset``        ``DoubleValue (-0.1)``                     the created WOSS objects will create a number of WossTotalRxRanges rx equally spaced in range \\|WossRxMaxRangeOffset-WossRxMinRangeOffset\\|
``WossRxMaxRangeOffset``        ``DoubleValue (0.1)``                      the created WOSS objects will create a number of WossTotalRxRanges rx equally spaced in range \\|WossRxMaxRangeOffset-WossRxMinRangeOffset\\|
``WossTotalRays``               ``IntegerValue (0)``                       the created WOSS objects will run bellhop with the given number of rays. 0 for auto; an explicit 1 is raised to 2 (a field run needs at least two beam angles) and forbidden beam/run-type combinations (eigenray/arrival runs with paraxial or simple-Gaussian beams) are rejected before Bellhop is launched
``WossMinAngle``                ``DoubleValue (-180.0)``                   the created WOSS objects will run bellhop with given starting launch angle
``WossMaxAngle``                ``DoubleValue (180.0)``                    the created WOSS objects will run bellhop with given ending launch angle
``WossSspDepthPrecision``       ``DoubleValue (1.0E-8)``                   the created WOSS objects will have the given SSP depth precision [m]
``WossSspNormalizedDepthSteps`` ``IntegerValue (-1)``                       the created WOSS objects will resample all SSP onto this number of equally-spaced depth points (one entry per step; values above 10000 are clamped; values <= 0 - the default - disable the resampling: an already-normalized matrix keeps its original depth nodes, a non-normalized map degrades to a single-profile grid)
``WossWorkDirPath``             ``StringValue ("./woss-output/work-dir")`` the created WOSS objects will create its temporary files in this directory (full path)
=============================== ========================================== ==========================================================================================================================================

**Bellhop configuration**

========================== ===================================== ==============================================================================================================================================
Attribute                  Type (default)                        Description
========================== ===================================== ==============================================================================================================================================
``WossBellhopPath``        ``StringValue ("")``                  the full path of bellhop executable. Leave blank if already in environment search path
``WossBellhopBinName``     ``StringValue ("bellhop.exe")``       the bellhop binary name. The default is "bellhop.exe"; in 3D/N×2D modes WOSS forces "bellhop3d.exe" regardless of this attribute (see Caveats)
``WossBellhopMode``        ``StringValue ("A")``                 the bellhop running mode. see WOSS doxygen for supported modes
``WossBellhopBeamOptions`` ``StringValue ("B")``                 the bellhop beam options. see WOSS doxygen for supported modes
``WossBellhopBathyType``   ``StringValue ("LL")``                the bellhop bathymetry type. see WOSS doxygen for supported modes
``WossBathyWriteMethod``   ``StringValue ("D")``                 the woss bathymetry write method. see WOSS doxygen for supported modes
``WossBellhopAltimType``   ``StringValue ("L")``                 the bellhop altimetry type. see WOSS doxygen for supported modes
``WossSimTime``            ``WossSimTimeValue (WossSimTime ())`` the created Woss objects will use the given SimTime for time evolution purposes
``WossBellhopArrSyntax``   ``IntegerValue (2)``                  Syntax to be used during bellhop arr file parsing, range [0-2]
``WossBellhopShdSyntax``   ``IntegerValue (1)``                  Syntax to be used during bellhop arr file parsing, range [0-1]
========================== ===================================== ==============================================================================================================================================

**3D Bellhop geometry and TX offsets (added by the 3D port)**

====================== ================================= ===========================================================================================================
Attribute              Type (default)                    Description
====================== ================================= ===========================================================================================================
``WossBellhopModel``   ``IntegerValue (0), range [0,2]`` Bellhop model to be used: 0 = BELLHOP_2D, 1 = BELLHOP_3D, 2 = BELLHOP_N2D
``WossMinThetaRx3D``   ``DoubleValue (-10.0)``           the minimum 3D receiver bearing angle [dec degrees]
``WossMaxThetaRx3D``   ``DoubleValue (10.0)``            the maximum 3D receiver bearing angle [dec degrees]
``WossThetaStepsRx3D`` ``IntegerValue (3)``              the total 3D receiver bearing angle steps; values below 3 are clamped up to 3 and even values are rounded up to the next odd value (odd >= 3)
``WossMinBetaTx3D``    ``DoubleValue (-10.0)``           the minimum 3D transmitter take-off angle [dec degrees]
``WossMaxBetaTx3D``    ``DoubleValue (10.0)``            the maximum 3D transmitter take-off angle [dec degrees]
``WossBetaStepsTx3D``  ``IntegerValue (3)``              the total 3D transmitter take-off angle steps; values below 3 are clamped up to 3 and even values are rounded up to the next odd value (odd >= 3)
``WossBoxX3D``         ``DoubleValue (-1.0)``            the 3D box x extent [km]; -1.0 means automatic (1.1 * tx-rx great circle distance)
``WossBoxY3D``         ``DoubleValue (-1.0)``            the 3D box y extent [km]; -1.0 means automatic (y range / 2)
``WossYRange3D``       ``DoubleValue (-1.0)``            the 3D environmental data grid y extent [m]; -1.0 means automatic (beam-spread driven)
``WossYSteps3D``       ``IntegerValue (15)``             the 3D environmental data grid y number of steps; a positive even value is rounded up to the next odd value
``WossTxMinXOffset``   ``DoubleValue (0.0)``             the minimum tx x offset [m]
``WossTxMinYOffset``   ``DoubleValue (0.0)``             the minimum tx y offset [m]
``WossTxMaxXOffset``   ``DoubleValue (0.0)``             the maximum tx x offset [m]
``WossTxMaxYOffset``   ``DoubleValue (0.0)``             the maximum tx y offset [m]
====================== ================================= ===========================================================================================================

**Manager / controller / box**

============================= ========================= =========================================================================================
Attribute                     Type (default)            Description
============================= ========================= =========================================================================================
``WossManagerDebug``          ``BooleanValue (false)``  A boolean that enables or disables the debug screen output of WossManager object
``WossManagerTimeEvoActive``  ``BooleanValue (false)``  A boolean that enables or disables the time evolution feature
``WossManagerTotalThreads``   ``IntegerValue (0)``      WossManager will try to run the given maximum of parallel Woss object. 0 for auto
``WossManagerSpaceSampling``  ``DoubleValue (0.0)``     WossManager will use the given radius [m] to sample the surface. 0 to disable the feature
``WossManagerUseMultithread`` ``BooleanValue (false)``  A boolean that enables or disables the multithread feature
``WossManagerUseThreadPool``  ``BooleanValue (false)``  A boolean that enables or disables the multithread thread pool feature
``WossManagerTimeArrAvg``     ``BooleanValue (false)``  A boolean that enables or disables the receiver-window averaging of getWossTimeArr results (false = point extraction at the queried rx depth/range)
``WossManagerPressureAvg``    ``BooleanValue (false)``  A boolean that enables or disables the receiver-window averaging of getWossPressure results (false = point extraction at the queried rx depth/range)
``WossTransHandlerDebug``     ``BooleanValue (false)``  A boolean that enables or disables the TransducerHandler's debug screen output
``WossControllerDebug``       ``BooleanValue (false)``  A boolean that enables or disables the WossController's debug screen output
``WossBoxDepth``              ``DoubleValue (-3000.0)`` The maximum depth to which Bellhop rays will be traced
``WossBoxRange``              ``DoubleValue (-3000.0)`` The maximum range to which Bellhop rays will be traced
============================= ========================= =========================================================================================

**Typical 3D configuration**

::

    wossHelper->SetAttribute ("WossBellhopModel", IntegerValue (1));
    wossHelper->SetAttribute ("WossBellhopMode", StringValue ("A"));
    wossHelper->SetAttribute ("WossBellhopBathyType", StringValue ("LL"));
    wossHelper->SetAttribute ("WossBathyWriteMethod", StringValue ("R"));
    wossHelper->SetAttribute ("WossBellhopAltimType", StringValue ("RL"));

Multithreading
==============

The module is compiled with ``-DWOSS_MULTITHREAD`` and two independent levels of
parallelism are available; they multiply each other:

#. **WOSS-side manager threads** — ``WossHelper`` owns two managers and selects one at
   ``Initialize ()`` time: the default ``WossManagerSimple<woss::WossManagerResDb>`` or,
   when ``WossManagerUseMultithread`` is ``true``, ``WossManagerSimple<woss::WossManagerResDbMT>``.
   The MT manager runs different (tx, rx, frequency) coordinate pairs concurrently, bounded
   by ``WossManagerTotalThreads`` (``0`` = automatic, capped by the WOSS library at 32);
   ``WossManagerUseThreadPool`` switches from one asynchronous task per pair to a reusable
   ``woss::ThreadPool``. Parallelism is pair-level only: a single pair is never split across
   threads.

#. **Bellhop-side OpenMP** — since the December-2026 Acoustics Toolbox release, ``bellhop``
   and ``bellhop3d`` trace their beam fan with OpenMP. WOSS launches Bellhop as a child
   process, so the child inherits ``OMP_NUM_THREADS`` from the simulator environment
   (default: all logical cores). Set it in the environment **before** launching the
   simulation; there is no ns-3 attribute for it.

Because each concurrent pair spawns its own Bellhop child process, the total number of
runnable threads is roughly ``WossManagerTotalThreads x OMP_NUM_THREADS``: keep this product
at or below the number of logical cores to avoid oversubscription (for example 8 concurrent
jobs are comfortable with ``OMP_NUM_THREADS=4``). Nested multithreading is not coordinated
automatically — WOSS does not cap ``OMP_NUM_THREADS`` from the manager concurrency level.

The ``woss-aloha-example`` exposes the manager level through its ``UseMultithread`` and
``UseThreadPool`` command-line parameters. Measured speed-ups and further details (wave vs
pool modes) are documented in the WOSS library multithreading guide [8]_ (``doc/MULTITHREAD.md``
in the WOSS source tree).

Tracing
=======

The woss-ns3 module does not define any ns-3 trace source: neither its model,
its helper nor its example code uses ``TracedCallback`` sinks or NetAnim trace
files. For channel-level visibility, combine the module with the standard ns-3
tracing facilities (for example ``AsciiTraceHelper`` installed on the UAN
devices), and export the WOSS channel results for offline analysis through the
``ResDb*`` attributes described in the Attributes section.

Logging
=======

The module logs through the standard ns-3 logging system. In this ns-3 tree,
logging is enabled at run time through the ``NS_LOG`` environment variable
(components separated by ``:``, flags separated by ``|``; see
``src/core/model/log.cc``). The following log components are defined by the
module (paths relative to ``src/woss-ns3/``):

- ``WossHelper`` — ``helper/woss-helper.cc:109``
- ``WossChannel`` — ``model/woss-channel.cc:54``
- ``WossPositionAllocator`` — ``model/woss-position-allocator.cc:41``
- ``WossPropModel`` — ``model/woss-prop-model.cc:39``
- ``WossWaypointMobilityModel`` — ``model/woss-waypoint-mobility-model.cc:37``

Enable one component with all its log levels, for example:

::

    NS_LOG="WossPropModel=all" ./build/src/woss-ns3/examples/ns3-dev-woss-aloha-example-default

(use ``**`` instead of ``all`` to also enable all log prefixes, ``*`` as the
component name to enable every component, e.g. ``NS_LOG="*"``).

Caveats
=======

- In 3D/N×2D modes (``WossBellhopModel`` = 1 or 2) WOSS always invokes the
  ``bellhop3d.exe`` binary: the name is forced internally, ``WossBellhopBinName``
  is ignored in those modes, and the directory containing the binary must be on
  the ``$PATH``.
- ``WossWorkDirPath`` (default ``./woss-output/work-dir``) holds the Bellhop
  input/output files (``.env``, ``.bty``, ``.ssp``, ``.arr``, ``.shd``,
  ``.ray``).
- ``WossSimTime`` is parsed as twelve ``|``-separated integers:
  ``start day|month|year|hour|minute|second|end day|month|year|hour|minute|second``
  (see ``operator >>`` for ``WossSimTime`` in ``helper/woss-helper.cc``). A
  malformed string, or a start/end time that is not a valid date, is rejected
  by the attribute parser; ``woss-aloha-example`` uses
  ``"1|10|2012|0|1|1|1|10|2012|0|1|1"``.
- ``WossHelper`` must be ``Initialize (Ptr<WossPropModel>)``ed before the
  simulation starts: ns-3 calls ``DoInitialize`` on created objects at run
  time, and an uninitialized helper aborts the simulation with
  ``NS_FATAL_ERROR`` ("Initialize (Ptr<WossPropModel> wossPropModel) has not
  been called!").
- Thorpe attenuation is hardcoded to ``true``: no attribute exposes it.
- There is no ``ResDbUsePressure`` attribute: results are stored as ``TimeArr``
  (see ``ResDbUseTimeArr``).
- The per-location 3D ``Set*`` methods reject single-sided calls (only ``tx``
  or only ``rx`` provided): they log ``NS_LOG_ERROR`` ("either both tx and rx
  or neither must be provided") and return ``false``
  (see WossHelper::SetMinThetaRx3D in helper/woss-helper.cc).
- The ``.nc`` database attributes (``SedimDb*FilePath``, ``SspDbCoordFilePath``,
  ``BathyDbCoordFilePath``) require a WOSS build with NetCDF support
  (``WOSS_NETCDF_SUPPORT`` / ``WOSS_NETCDF4_SUPPORT``).
- Use the ``WossManagerTimeArrAvg``/``WossManagerPressureAvg`` attributes (``true``)
  for full receiver-window averaged extraction.

Validation
**********

The WOSS framework and its Bellhop integration has been validated by theoretical comparisons and
sea trials. For more information see [5]_

The module ships an automated test suite (``WossTest``, ``Woss3DTest``, ``WossN2DTest`` and ``WossGridPositionAllocatorTest``) registered under the suite name ``devices-woss``. Run it from the ns-3 root directory with:

::

    ./test.py --suite=devices-woss


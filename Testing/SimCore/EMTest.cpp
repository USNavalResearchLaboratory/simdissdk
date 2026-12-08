/* -*- mode: c++ -*- */
/****************************************************************************
 *****                                                                  *****
 *****                   Classification: UNCLASSIFIED                   *****
 *****                    Classified By:                                *****
 *****                    Declassify On:                                *****
 *****                                                                  *****
 ****************************************************************************
 *
 *
 * Developed by: Naval Research Laboratory, Tactical Electronic Warfare Div.
 *               EW Modeling & Simulation, Code 5773
 *               4555 Overlook Ave.
 *               Washington, D.C. 20375-5339
 *
 * License for source code is in accompanying LICENSE.txt file. If you did
 * not receive a LICENSE.txt with this code, email simdis@us.navy.mil.
 *
 * The U.S. Government retains all rights to use, duplicate, distribute,
 * disclose, or release this software.
 *
 */
#include <iostream>
#include <sstream>
#include "simCore/Calc/Angle.h"
#include "simCore/Common/SDKAssert.h"
#include "simCore/EM/AntennaPattern.h"
#include "simCore/EM/ElectroMagRange.h"
#include "simCore/EM/Propagation.h"
#include "simCore/EM/RadarCrossSection.h"

#define EXAMPLE_RCS_FILE                  "fake_rcs_3.rcs"

namespace
{
#ifdef _WIN32
const char PATH_SEP = '\\';
#else
const char PATH_SEP = '/';
#endif


/*
RCS files are organized into hierarchical containers stored under polarity, frequency and elevation.
A given polarity can have one or more frequencies associated with it.
A given frequency can have one or more elevation values, and an elevation can have one or more data pairings of azimuth and RCS values.

If the beam's polarity is not found in the RCS file, -300 dB is returned.
If an Unknown polarization is specified by the beam, the RCS pattern will use the first polarization found in the data structure.
Frequency uses a nearest neighbor lookup. Azimuth and elevation values are interpolated.
*/

int rcsTest(int argc, char* argv[])
{
  int rv = 0;
  std::string filepath;

  if (argc >= 2)
  {
    filepath = argv[1];
  }
  else if (getenv("SIMDIS_SDK_FILE_PATH"))
  {
    const char *env = getenv("SIMDIS_SDK_FILE_PATH");
    rv += SDK_ASSERT(env[0] != '\0');
    filepath = env;
    filepath += "/data/rcs/";
    filepath.append(EXAMPLE_RCS_FILE);
  }
  else
  {
    std::cerr << "Skipping test, failed to find RCS file" << std::endl;
    return 0;
  }

  simCore::RadarCrossSection* rcsData_ = simCore::RcsFileParser::loadRCSFile(filepath);
  rv += SDK_ASSERT(rcsData_!=nullptr);

  simCore::PolarityType polarity;
  float freqHz;
  double elevR;
  double azimR;
  float tableValue;   // correct value as determined by visual inspection of data file
  float rcsValue_dB;

  // If the beam's polarity is not found in the RCS file, -300 dB is returned. (regardless of other inputs)
  polarity = simCore::POLARITY_LINEAR;
  freqHz = 9000.0f;
  elevR = (simCore::DEG2RAD * 0.0f);
  azimR = (simCore::DEG2RAD * 10.0f);
  rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
  rv += SDK_ASSERT(rcsValue_dB == -300);

  polarity = simCore::POLARITY_LINEAR;
  freqHz = 30000.0f;
  elevR = (simCore::DEG2RAD * 0.0f);
  azimR = (simCore::DEG2RAD * 10.0f);
  rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
  rv += SDK_ASSERT(rcsValue_dB == -300);

  polarity = simCore::POLARITY_LINEAR;
  freqHz = 9000.0f;
  elevR = (simCore::DEG2RAD * -20.0f);
  azimR = (simCore::DEG2RAD * 10.0f);
  rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
  rv += SDK_ASSERT(rcsValue_dB == -300);


  // test exact match lookups
  polarity = simCore::POLARITY_VERTICAL;
  freqHz = 9000.0f;
  elevR = (simCore::DEG2RAD * 0.0f);
  azimR = (simCore::DEG2RAD * 10.0f);
  tableValue = 40.0f;
  rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
  rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));

  polarity = simCore::POLARITY_HORIZONTAL;
  freqHz = 9000.0f;
  elevR = (simCore::DEG2RAD * 0.0f);
  azimR = (simCore::DEG2RAD * 10.0f);
  tableValue = 30.0f;
  rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
  rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));


  // test return for unknown polarity:
  // If an Unknown polarization is specified by the beam, the RCS pattern will use the first polarization found in the data structure.
  polarity = simCore::POLARITY_UNKNOWN;
  freqHz = 9000.0f;
  elevR = (simCore::DEG2RAD * 0.0f);
  azimR = (simCore::DEG2RAD * 10.0f);
  tableValue = 30.0f;
  rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
  rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));

  // Frequency uses a nearest neighbor lookup.
  {
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 9000.0f;
    elevR = (simCore::DEG2RAD * 0.0f);
    azimR = (simCore::DEG2RAD * 10.0f);
    tableValue = 40.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));

    freqHz = 8000.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));

    freqHz = 11000.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));
  }
  {
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 13000.0f;
    elevR = (simCore::DEG2RAD * 0.0f);
    azimR = (simCore::DEG2RAD * 10.0f);
    tableValue = 46.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));

    freqHz = 11001.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));

    freqHz = 14000.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));
  }
  {
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 15000.0f;
    elevR = (simCore::DEG2RAD * 0.0f);
    azimR = (simCore::DEG2RAD * 10.0f);
    tableValue = 37.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));

    freqHz = 14001.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));

    freqHz = 15001.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));
  }


  // test elevation angles that are outside table limits
  {
    // min table value
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 9000.0f;
    azimR = (simCore::DEG2RAD * 5.0);
    elevR = (simCore::DEG2RAD * 0.0);
    tableValue = 38.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));
    // value below min value clamps to min value
    elevR = (simCore::DEG2RAD * -10.0);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));
  }

  {
    // max table value
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 9000.0f;
    azimR = (simCore::DEG2RAD * 5.0);
    elevR = (simCore::DEG2RAD * 60.0);
    tableValue = 33.8f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));
    // value above max value clamps to max value
    elevR = (simCore::DEG2RAD * 70.0);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue, 4e-06));
  }

  // test interpolation of elevation angle; interpolation operates on values in linear scale, not dB.
  {
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 9000.0f;
    azimR = simCore::DEG2RAD * 5.0;

    elevR = (simCore::DEG2RAD * 0.0);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, 38.0f, 4e-06));
    float rcsValueL1 = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);

    elevR = (simCore::DEG2RAD * 30.0);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, 35.8f, 4e-06));
    float rcsValueL2 = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);

    // casts to double are important, as (rcsValueL1 + rcsValueL2) / 2.0 leads to loss of precision on order of 3e-04
    double interpolatedValue = (static_cast<double>(rcsValueL1) + static_cast<double>(rcsValueL2)) / 2.0;

    // limits of float and extra calculation due to interpolation impose the 3e-04 precision limit
    elevR = (simCore::DEG2RAD * 15.0);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    // this value determined from calculation, displayed here only to show that interpolation does not operate on dB scale  (38+35.8)/2 = 36.9
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, 37.0378418f, 4e-06));
    float rcsValueLI = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValueLI, interpolatedValue, 3e-04));

    elevR = (simCore::DEG2RAD * 375.0);
    rcsValueLI = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValueLI, interpolatedValue, 3e-04));

    elevR = (simCore::DEG2RAD * -345.0);
    rcsValueLI = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValueLI, interpolatedValue, 3e-04));
  }
  // once again, interpolation of elev angle, but with different values
  {
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 9000.0f;
    azimR = simCore::DEG2RAD * 5.0;

    elevR = (simCore::DEG2RAD * 30.0);
    float rcsValueL1 = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);

    elevR = (simCore::DEG2RAD * 60.0);
    float rcsValueL2 = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);

    // casts to double are important, as (rcsValueL1 + rcsValueL2) / 2.0 leads to loss of precision on order of 3e-04
    double interpolatedValue = (static_cast<double>(rcsValueL1) + static_cast<double>(rcsValueL2)) / 2.0;

    // limits of float and extra calculation due to interpolation impose the 3e-04 precision limit
    elevR = (simCore::DEG2RAD * 45.0);
    float rcsValueLI = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValueLI, interpolatedValue, 3e-04));

    elevR = (simCore::DEG2RAD * 405.0);
    rcsValueLI = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValueLI, interpolatedValue, 3e-04));

    elevR = (simCore::DEG2RAD * -315.0);
    rcsValueLI = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValueLI, interpolatedValue, 3e-04));
  }

  // test wrap around of azimuth angles
  {
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 9000.0f;
    elevR = (simCore::DEG2RAD * 0.0);

    azimR = (simCore::DEG2RAD * 5.0);
    tableValue = 38.0f;
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue));

    azimR = (simCore::DEG2RAD * 365.0);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue));

    azimR = (simCore::DEG2RAD * -355.0);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, tableValue));
  }

  // test interpolation of azimuth angle; interpolation operates on values in linear scale, not dB.
  {
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 9000.0f;
    elevR = (simCore::DEG2RAD * 0.0);

    azimR = (simCore::DEG2RAD * 5.0);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, 38.0f));
    float rcsValueL1 = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);

    azimR = (simCore::DEG2RAD * 10.0);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, 40.0f));
    float rcsValueL2 = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);

    // casts to double are important, as (rcsValueL1 + rcsValueL2) / 2.0 leads to loss of precision on order of 3e-04
    double interpolatedValue = (static_cast<double>(rcsValueL1) + static_cast<double>(rcsValueL2)) / 2.0;

    azimR = (simCore::DEG2RAD * 7.5);
    rcsValue_dB = rcsData_->RCSdB(freqHz, azimR, elevR, polarity);
    // this value determined from calculation, displayed here only to show that interpolation does not operate on dB scale
    rv += SDK_ASSERT(simCore::areEqual(rcsValue_dB, 39.1141281f, 4e-06));
    float rcsValueLI = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValueLI, interpolatedValue, 3e-04));
  }
  // again, with different values
  {
    polarity = simCore::POLARITY_VERTICAL;
    freqHz = 9000.0f;
    elevR = (simCore::DEG2RAD * 30.0);

    azimR = (simCore::DEG2RAD * 20.0);
    float rcsValueL1 = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);

    azimR = (simCore::DEG2RAD * 25.0);
    float rcsValueL2 = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);

    // casts to double are important, as (rcsValueL1 + rcsValueL2) / 2.0 leads to loss of precision on order of 3e-04
    double interpolatedValue = (static_cast<double>(rcsValueL1) + static_cast<double>(rcsValueL2)) / 2.0;

    azimR = (simCore::DEG2RAD * 22.5);
    float rcsValueLI = rcsData_->RCSsm(freqHz, azimR, elevR, polarity);
    rv += SDK_ASSERT(simCore::areEqual(rcsValueLI, interpolatedValue, 3e-04));
  }
  delete rcsData_;
  return rv;
}


int testTwoWayRcvdPowerFreeSpace()
{
  try
  {
    double rv = 0;
    int err = 0;
    std::cout << "  testTwoWayRcvdPowerFreeSpace..." << std::endl;

    // example from EW & Radar Handbook (https://apps.dtic.mil/sti/tr/pdf/ADA617071.pdf) page 4-4.7
    rv = simCore::getRcvdPowerFreeSpace(31000, 5000, 10000, 45, 40, 9, 5, false);
    std::cout << "two-way: " << rv << std::endl;
    err += SDK_ASSERT(simCore::areEqual(rv, -107.52, 0.05));
    rv = simCore::getRcvdPowerFreeSpace(31000, 7000, 10000, 45, 40, 9, 5, false);
    std::cout << "two-way: " << rv << std::endl;
    err += SDK_ASSERT(simCore::areEqual(rv, -110.44, 0.05));
    return err;
  }
  catch (std::exception const & ex)
  {
    std::cerr << "\n< EXC > The following exception was raised:\n\t " << ex.what() << std::endl;
  }
  catch (...)
  {
    std::cerr << "\n< EXC > An unexpected exception was raised!\n" << std::endl;
  }
  return 1;
}

int testTwoWayFreeSpaceRange()
{
  double rangeM = 0;
  int err = 0;

  // example from EW & Radar Handbook (https://apps.dtic.mil/sti/tr/pdf/ADA617071.pdf) page 4-4.7
  rangeM = simCore::getTwoWayFreeSpaceRange(-107.534, 5000, 10000, 45, 40, 5, 9);
  err += SDK_ASSERT(simCore::areEqual(rangeM, 31000, 0.9));

  rangeM = simCore::getTwoWayFreeSpaceRange(-110.456, 7000, 10000, 45, 40, 5, 9);
  err += SDK_ASSERT(simCore::areEqual(rangeM, 31000, 0.9));

  // safely handles -infinity
  rangeM = simCore::getTwoWayFreeSpaceRange(-std::numeric_limits<double>::infinity(), 7000, 10000, 45, 40, 5, 9);
  err += SDK_ASSERT(rangeM == 0.);

  return err;
}

int testOneWayRcvdPowerFreeSpace()
{
  try
  {
    double rv = 0;
    int err = 0;
    std::cout << "  testOneWayRcvdPowerFreeSpace..." << std::endl;

    // example from EW & Radar Handbook (https://apps.dtic.mil/sti/tr/pdf/ADA617071.pdf) page 4-3.9
    rv = simCore::getRcvdPowerFreeSpace(31000, 5000, 10000, 45, 0, 1, 5, true);
    std::cout << "one-way: " << rv << std::endl;
    err += SDK_ASSERT(simCore::areEqual(rv, -56.25, 0.05));
    rv = simCore::getRcvdPowerFreeSpace(31000, 7000, 10000, 45, 0, 1, 5, true);
    std::cout << "one-way: " << rv << std::endl;
    err += SDK_ASSERT(simCore::areEqual(rv, -59.17, 0.05));
    return err;
  }
  catch (std::exception const & ex)
  {
    std::cerr << "\n< EXC > The following exception was raised:\n\t " << ex.what() << std::endl;
  }
  catch (...)
  {
    std::cerr << "\n< EXC > An unexpected exception was raised!\n" << std::endl;
  }
  return 1;
}

int testOneWayFreeSpaceRangeLoss()
{
  try
  {
    double esmRngM;
    double fsLossDb;
    int err = 0;
    std::cout << "  testOneWayFreeSpaceRangeLoss..." << std::endl;

    // test inputs and outputs from Table 4-2, "Specification for Radar Free-Space Detection Range and Free-Space Intercept Range Calculations"
    // Test 1
    esmRngM = simCore::getOneWayFreeSpaceRangeAndLoss(5.0, 100.0, 100.0, -10.0, &fsLossDb);
    err += SDK_ASSERT(simCore::areEqual(esmRngM, 400.0, 250.0));
    err += SDK_ASSERT(simCore::areEqual(fsLossDb, 65, 0.05));
    // Test 2
    esmRngM = simCore::getOneWayFreeSpaceRangeAndLoss(50.0, 100.0, 10000000.0, -10, &fsLossDb);
    err += SDK_ASSERT(simCore::areEqual(esmRngM, 23855300.0, 250.0));
    err += SDK_ASSERT(simCore::areEqual(fsLossDb, 160.0, 0.05));
    // Test 3
    esmRngM = simCore::getOneWayFreeSpaceRangeAndLoss(-5.0, 20000.0, 10000000.0, -150.0, &fsLossDb);
    // The reported value in the table has rounding errors, use a tolerance of 2 km
    err += SDK_ASSERT(simCore::areEqual(esmRngM, 2121068800.0, 2000.0));
    err += SDK_ASSERT(simCore::areEqual(fsLossDb, 245.0, 0.05));
    // Test 4
    esmRngM = simCore::getOneWayFreeSpaceRangeAndLoss(50.0, 20000.0, 10000000.0, -150.0, &fsLossDb);
    err += SDK_ASSERT(simCore::areEqual(esmRngM, 1192765322500.0, 2500));
    // The reported value in the table has significant rounding errors
    // err += SDK_ASSERT(simCore::areEqual(esmRngKm, 1.193e9, 0.25));
    err += SDK_ASSERT(simCore::areEqual(fsLossDb, 300.0, 0.05));
    // Test 5
    esmRngM = simCore::getOneWayFreeSpaceRangeAndLoss(35.0, 5500.0, 1000000.0, -90.0, &fsLossDb);
    err += SDK_ASSERT(simCore::areEqual(esmRngM, 243905900.0, 250.0));
    err += SDK_ASSERT(simCore::areEqual(fsLossDb, 215.0, 0.05));

    return err;
  }
  catch (std::exception const & ex)
  {
    std::cerr << "\n< EXC > The following exception was raised:\n\t " << ex.what() << std::endl;
  }
  catch (...)
  {
    std::cerr << "\n< EXC > An unexpected exception was raised!\n" << std::endl;
  }
  return 1;
}

int testLossToPpf()
{
  // simple test using values plucked from AREPS datafile myTest_APM_000_00_00.txt
  // Height(7) = 84.611, lines 2061 and 10925; 1st range point
  const double freqMHz = 3000.;
  const double height = 84.611 - 69.494;
  const double range = 631.364;
  const short loss_cB = 1075;
  const short ppf_cB = -95;
  int rv = 0;

  const double slantRange = sqrt(height*height + range*range);
  const double LOSS_PPF_ACCURACY_DB = 0.04;
  const double ppf_dB = simCore::lossToPpf(slantRange, freqMHz, loss_cB * .1);
  rv += SDK_ASSERT(ppf_dB != simCore::SMALL_DB_VAL);
  rv += SDK_ASSERT(simCore::areEqual(ppf_cB * 0.1, ppf_dB, LOSS_PPF_ACCURACY_DB));

  return rv;
}

int antennaPatternTest(int argc, char* argv[])
{
  std::string filepath;
  int rv = 0;
  if (argc > 2)
  {
    filepath = argv[2];
    filepath += PATH_SEP;
  }
  else if (getenv("SIMDIS_SDK_FILE_PATH"))
  {
    const char *env = getenv("SIMDIS_SDK_FILE_PATH");
    rv += SDK_ASSERT(env[0] != '\0');
    filepath = env;
    filepath += "/data/ant/";
  }
  else
  {
    std::cerr << "Skipping test, failed to find antenna file path" << std::endl;
    return 0;
  }

  // used and reused for gain calculations
  simCore::AntennaGainParameters antennaGainParameters;
  antennaGainParameters.azim_ = .57f;
  antennaGainParameters.elev_ = .57f;
  antennaGainParameters.freq_ = 3e+9f;


  simCore::AntennaPattern* pattern = nullptr;
  const std::string bilinear = filepath + "bilinear.apbf";
  {
    pattern = simCore::loadPatternFile(bilinear, 3.0e+003);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
    {
      float min, max;
      pattern->minMaxGain(&min, &max, antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(min, -49.3984795f));
      rv += SDK_ASSERT(simCore::areEqual(max, -0.964999974f));
      // gain calc simply tests that same result continues to be returned; not testing validity of calc, not based on gold data.
      const float gain = pattern->gain(antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(gain, -31.4724312f));
      delete pattern;
    }
    pattern = nullptr;
  }
  {
    pattern = simCore::loadPatternFile(bilinear, 2.51e+003);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
      delete pattern;
    pattern = nullptr;
  }
  {
    pattern = simCore::loadPatternFile(bilinear, 3.49e+003);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
      delete pattern;
    pattern = nullptr;
  }
  // successful test will output ERROR message to console
  {
    pattern = simCore::loadPatternFile(bilinear, 2.5e+003);
    rv += SDK_ASSERT(nullptr == pattern);
  }
  // successful test will output ERROR message to console
  {
    pattern = simCore::loadPatternFile(bilinear, 3.5e+003);
    rv += SDK_ASSERT(nullptr == pattern);
  }

  const std::string monopulse = filepath + "monopulse.apmf";
  {
    pattern = simCore::loadPatternFile(monopulse, 3.0e+003);
    rv += SDK_ASSERT(nullptr != pattern);
    {
      float min, max;
      pattern->minMaxGain(&min, &max, antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(min, -49.3767319f));
      rv += SDK_ASSERT(simCore::areEqual(max, -0.964999974f));
      // gain calc simply tests that same result continues to be returned; not testing validity of calc, not based on gold data.
      const float gain = pattern->gain(antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(gain, -31.4642982f));
      delete pattern;
    }
    pattern = nullptr;
  }
  {
    pattern = simCore::loadPatternFile(monopulse, 2.51e+003);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
      delete pattern;
    pattern = nullptr;
  }
  {
    pattern = simCore::loadPatternFile(monopulse, 3.49e+003);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
      delete pattern;
    pattern = nullptr;
  }
  // successful test will output ERROR message to console
  {
    pattern = simCore::loadPatternFile(monopulse, 2.5e+003);
    rv += SDK_ASSERT(nullptr == pattern);
  }
  // successful test will output ERROR message to console
  {
    pattern = simCore::loadPatternFile(monopulse, 3.5e+003);
    rv += SDK_ASSERT(nullptr == pattern);
  }


  {
    pattern = simCore::loadPatternFile(filepath + "umts.aprf", -0.0);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
    {
      // these tests verify that same result continues to be returned; not testing validity of calc, not based on gold data.
      float min, max;
      pattern->minMaxGain(&min, &max, antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(min, -28.8517990f));
      rv += SDK_ASSERT(simCore::areEqual(max, 15.1331997f));
      const float gain = pattern->gain(antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(gain, -2.80341649f));
      delete pattern;
    }
    pattern = nullptr;
  }

  {
    pattern = simCore::loadPatternFile(filepath + "24032g.nsm", -0.0);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
    {
      // these tests verify that same result continues to be returned; not testing validity of calc, not based on gold data.
      float min, max;
      pattern->minMaxGain(&min, &max, antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(min, 6.90000105f));
      rv += SDK_ASSERT(simCore::areEqual(max, 25.1000004f));
      const float gain = pattern->gain(antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(gain, -300.f));
      delete pattern;
    }
    pattern = nullptr;
  }

  {
    pattern = simCore::loadPatternFile(filepath + "dipoleXFDTD.uan", -0.0);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
    {
      // these tests verify that same result continues to be returned; not testing validity of calc, not based on gold data.
      float min, max;
      pattern->minMaxGain(&min, &max, antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(min, -123.439102f));
      rv += SDK_ASSERT(simCore::areEqual(max, 4.30130720f));
      const float gain = pattern->gain(antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(gain, 0.920442045f));
      delete pattern;
    }
    pattern = nullptr;
  }

  {
    pattern = simCore::loadPatternFile(filepath + "ant_sidelobes.aptf", -0.0);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
    {
      // these tests verify that same result continues to be returned; not testing validity of calc, not based on gold data.
      float min, max;
      pattern->minMaxGain(&min, &max, antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(min, -60.f));
      rv += SDK_ASSERT(simCore::areEqual(max, 0.f));
      const float gain = pattern->gain(antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(gain, -55.7457581f));
      delete pattern;
    }
    pattern = nullptr;
  }

  {
    pattern = simCore::loadPatternFile(filepath + "cardioid_az.txt", -0.0);
    rv += SDK_ASSERT(nullptr != pattern);
    if (pattern)
    {
      // these tests verify that same result continues to be returned; not testing validity of calc, not based on gold data.
      float min, max;
      pattern->minMaxGain(&min, &max, antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(min, -99.9899979f));
      rv += SDK_ASSERT(simCore::areEqual(max, 4.78000021f));
      const float gain = pattern->gain(antennaGainParameters);
      rv += SDK_ASSERT(simCore::areEqual(gain, 2.88438296f));
      delete pattern;
    }
    pattern = nullptr;
  }


  return rv;
}

int testMaximumUnambiguousRange()
{
  double prf_hz = 1000.; // hz
  double pulseWidth_uS = 0.; // uS
  auto umr_m = simCore::maximumUnambiguousDetectionRange(prf_hz, pulseWidth_uS);
  auto rv = SDK_ASSERT(simCore::areEqual(umr_m, 149851.273617));
  pulseWidth_uS = 9.; // uS
  umr_m = simCore::maximumUnambiguousDetectionRange(prf_hz, pulseWidth_uS);
  rv = SDK_ASSERT(simCore::areEqual(umr_m, 148502.612155));
  return rv;
}

int testBeamWidthAntennaPattern()
{
  int rv = 0;
  std::cout << "  testBeamWidthAntennaPattern..." << std::endl;

  // Create a dummy stream that mimics a Type 1 (Beamwidth) Antenna Table file
  const std::string BEAMWIDTH_ANTENNA_FILE = R"(// Dummy Type 1 (beamwidth) antenna pattern table
1 1      // Type 1, Symmetry 1
5        // 5 data points
0.0   0.0
0.5  -3.0
1.0 -10.0
1.5 -20.0
2.0 -30.0
)";
  std::stringstream ss(BEAMWIDTH_ANTENNA_FILE);

  simCore::AntennaPatternTable apt;
  const int readStat = apt.readPat(ss);

  rv += SDK_ASSERT(readStat == 0);
  rv += SDK_ASSERT(apt.valid());

  // Set up parameters: 0.1 rad beamwidths, 10.0 dB reference gain
  simCore::AntennaGainParameters params;
  params.hbw_ = 0.1f;
  params.vbw_ = 0.1f;
  params.refGain_ = 10.0f;

  // Unweighted, exact match
  // 0.05 rad / 0.1 hbw = 0.5 BW on azim axis
  // 0.0 rad  / 0.1 vbw = 0.0 BW on elev axis
  params.azim_ = 0.05f;
  params.elev_ = 0.0f;
  params.weighting_ = false;
  float gain = apt.gain(params);
  // Math: az_gain(at 0.5) = -3.0. el_gain(at 0.0) = 0.0
  // Unweighted formula: refGain + (az_gain + el_gain) / 2
  // 10.0 + (-3.0 + 0.0) / 2 = 8.5 dB
  rv += SDK_ASSERT(simCore::areEqual(gain, 8.5f, 1e-4f));

  // Weighted, exact match
  // With 0.5 BW azim and 0.0 BW elev, radius (phi) = 0.5
  params.weighting_ = true;
  gain = apt.gain(params);
  // Math: phi = 0.5. Lookup both axes at phi (0.5) -> -3.0 for both
  // Weighted formula (when hbw == vbw): refGain + (az_gain + el_gain) / 2
  // 10.0 + (-3.0 + -3.0) / 2 = 7.0 dB
  rv += SDK_ASSERT(simCore::areEqual(gain, 7.0f, 1e-4f));

  // Unweighted Interpolation
  // 0.075 rad / 0.1 hbw = 0.75 BW on azim axis
  params.azim_ = 0.075f;
  params.elev_ = 0.0f;
  params.weighting_ = false;
  gain = apt.gain(params);
  // Math: az_gain = interp(-3.0 to -10.0 at 0.75) = -6.5. el_gain = 0.0
  // 10.0 + (-6.5 + 0.0) / 2 = 6.75 dB
  rv += SDK_ASSERT(simCore::areEqual(gain, 6.75f, 1e-4f));

  // Out of bounds query
  // 0.25 rad / 0.1 hbw = 2.5 BW on azim axis (exceeds table max of 2.0 BW)
  params.azim_ = 0.25f;
  gain = apt.gain(params);
  // Math: gainAtAngle fails to find a valid bounds so it returns SMALL_DB_VAL (-300.f)
  // calculateGain bubbles that up if any axis fails
  rv += SDK_ASSERT(simCore::areEqual(gain, simCore::SMALL_DB_VAL));

  return rv;
}

}

int EMTest(int argc, char* argv[])
{
  int rv = 0;

  rv += rcsTest(argc, argv);
  rv += testTwoWayRcvdPowerFreeSpace();
  rv += testTwoWayFreeSpaceRange();
  rv += testOneWayRcvdPowerFreeSpace();
  rv += testOneWayFreeSpaceRangeLoss();
  rv += testLossToPpf();
  rv += antennaPatternTest(argc, argv);
  rv += testMaximumUnambiguousRange();
  rv += testBeamWidthAntennaPattern();

  std::cout << "EMTests " << ((rv == 0) ? "Passed" : "Failed") << std::endl;

  return rv;
}

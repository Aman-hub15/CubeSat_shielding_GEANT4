Put the spectrum files produced by scripts/prepare_spectra.py here:

  trapped_protons.csv          orbit-averaged differential flux   [cm^-2 s^-1 MeV^-1]  (kind "rate")
  trapped_electrons.csv        orbit-averaged differential flux   [cm^-2 s^-1 MeV^-1]  (kind "rate")
  solar_protons_mission.csv    mission differential fluence       [cm^-2 MeV^-1]       (kind "fluence")
  shieldose2_reference.csv     SHIELDOSE-2 total dose: thickness_mm,dose_rad (optional)

Format: two columns "energy_MeV,differential_value"; lines starting with '#' and
text headers are ignored. Energies must increase strictly. See README.md, section 6.

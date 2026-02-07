// First-order saturation kinetics (purely numerical test)
dqdt = kAds*(qMax - q);

// Explicit update
q += runTime.deltaT()*dqdt;

Info << "Max dqdt = " << gMax(dqdt) << endl;

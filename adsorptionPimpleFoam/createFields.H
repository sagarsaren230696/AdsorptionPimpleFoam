#include "createRDeltaT.H"

Info<< "Reading thermophysical properties\n" << endl;

autoPtr<fluidThermo> pThermo
(
    fluidThermo::New(mesh)
);
fluidThermo& thermo = pThermo();
thermo.validate(args.executable(), "h", "e");

volScalarField& p = thermo.p();

volScalarField rho
(
    IOobject
    (
        "rho",
        runTime.timeName(),
        mesh,
        IOobject::READ_IF_PRESENT,
        IOobject::AUTO_WRITE
    ),
    thermo.rho()
);

Info<< "Reading field U\n" << endl;
volVectorField U
(
    IOobject
    (
        "U",
        runTime.timeName(),
        mesh,
        IOobject::MUST_READ,
        IOobject::AUTO_WRITE
    ),
    mesh
);

#include "compressibleCreatePhi.H"

pressureControl pressureControl(p, rho, pimple.dict(), false);

mesh.setFluxRequired(p.name());

Info<< "Creating adsorption model\n" << endl;
IOdictionary adsorptionDict
(
    IOobject
    (
        "adsorptionProperties",
        runTime.constant(),
        mesh,
        IOobject::MUST_READ,
        IOobject::NO_WRITE
    )
);

scalar eps   = readScalar(adsorptionDict.lookup("porosity"));
//scalar rhoS  = readScalar(adsorptionDict.lookup("solidDensity"));
//scalar kAds  = readScalar(adsorptionDict.lookup("kAds"));
scalar qMax  = readScalar(adsorptionDict.lookup("qMax"));
//scalar dHads = readScalar(adsorptionDict.lookup("heatOfAds"));

dimensionedScalar kAds
(
    "kAds",
    dimless/dimTime,
    adsorptionDict.lookup("kAds")
);

dimensionedScalar rhoS
(
    "rhoS",
    dimDensity,
    adsorptionDict.lookup("solidDensity")
);

dimensionedScalar dHads
(
    "dHads",
    dimEnergy/dimMass,
    adsorptionDict.lookup("heatOfAds")
);

volScalarField q
(
    IOobject
    (
        "q",
        runTime.timeName(),
        mesh,
        IOobject::READ_IF_PRESENT,
        IOobject::AUTO_WRITE
    ),
    mesh,
    dimensionedScalar("q", dimMass/dimMass, 0.0)
);

volScalarField dqdt
(
    IOobject
    (
        "dqdt",
        runTime.timeName(),
        mesh,
        IOobject::NO_READ,
        IOobject::NO_WRITE
    ),
    mesh,
    dimensionedScalar("dqdt", dimless/dimTime, 0.0)
);

volScalarField mDotAds
(
    IOobject
    (
        "mDotAds",
        runTime.timeName(),
        mesh,
        IOobject::NO_READ,
        IOobject::NO_WRITE
    ),
    mesh,
    dimensionedScalar("mDotAds", dimMass/dimVolume/dimTime, 0.0)
);


Info<< "Creating turbulence model\n" << endl;
autoPtr<compressible::turbulenceModel> turbulence
(
    compressible::turbulenceModel::New
    (
        rho,
        U,
        phi,
        thermo
    )
);

#include "createDpdt.H"

#include "createK.H"

#include "createMRF.H"

const dimensionedScalar rhoMax("rhoMax", dimDensity, GREAT, pimple.dict());
const dimensionedScalar rhoMin("rhoMin", dimDensity, Zero, pimple.dict());

#include "createFvOptions.H"

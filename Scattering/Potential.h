#pragma once

// the referred formulae are from the book
// Computational Physics by J M Thijssen
// isbn: 9780521833462, https://doi.org/10.1017/CBO9781139171397
// the theory is in chapter 2

// the parameters and theory and experimental data can be found in
// Molecular beam scattering studies of orbiting resonances and the determination of van der Waals potentials for H–Ne, Ar, Kr, and Xe and for H2–Ar, Kr, and Xe
// by J. Peter Toennies, Wolfgang Welz, and Günther Wolf
// The Journal of Chemical Physics 71, 614 (1979), https://doi.org/10.1063/1.438414

namespace Scattering
{

	namespace AtomicUnits
	{
		// 2022 CODATA, https://physics.nist.gov/cuu/Constants/Table/allascii.txt
		inline constexpr double meVPerHartree = 1000. * 27.211386245981;
		inline constexpr double angstromsPerBohr = 0.529177210544;
		inline constexpr double electronMassInDaltons = 5.485799090441E-4;
	}

	class Potential
	{
	public:
		virtual ~Potential() = default;
		virtual double operator()(double position) const = 0;
		virtual double getConstant() const { return 1; }
	};


	// just an example for another potential, it was used for tests while implementing the code
	// see the book for details
	class HarmonicPotential : public Potential
	{
	public:
		double operator()(double position) const override
		{
			return position * position;
		}
	};


	class LennardJonesPotential : public Potential
	{
	public:
		// pass meV and Angstroms, the atomic mass in Daltons
		// default parameters for H-Kr
		LennardJonesPotential(double epsilon = 5.9, double rho = 3.57, double m1 = 1., double m2 = 84.) : m_epsilon(epsilon), m_rho(rho)
		{
			// use atomic units so hbar is 1
			m_epsilon /= AtomicUnits::meVPerHartree;
			m_rho /= AtomicUnits::angstromsPerBohr;

			// I think the chart in the book uses 1 for this, if a Hydrogen atom and a heavy one are involved it's a good approximation
			const double reducedMass = m1 * m2 / (m1 + m2);

			// this is 1 / (hbar^2 / (2m)) = 2 m / hbar^2
			Constant = 2. * reducedMass / AtomicUnits::electronMassInDaltons;
		}


		double operator()(double position) const override
		{
			const double rhor = m_rho / position;

			return m_epsilon * (pow(rhor, 12.) - 2. * pow(rhor, 6.));
		}

		inline double SolutionForSmallR(double r) const
		{
			const double C = sqrt(Constant * m_epsilon / 25.);

			return exp(-C * pow(r, -5)); // see eq 2.17
		}

		// it's just the derivative of the above function
		inline double DerivativeForSmallR(double r) const
		{
			const double C = sqrt(Constant * m_epsilon / 25.);

			return 5. * C * pow(r, -6) * SolutionForSmallR(r);
		}

		inline double getEpsilon() const { return m_epsilon; }

		inline double getRho() const { return m_rho; }

		double getConstant() const override { return Constant; }

	private:
		double Constant;

		double m_epsilon;
		double m_rho;
	};

}


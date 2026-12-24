#pragma once

// the referred formulae are from the book
// Computational Physics by J M Thijssen
// isbn: 9780521833462, https://doi.org/10.1017/CBO9781139171397
// the theory is in chapter 2

// the parameters and theory and experimental data can be found in
// Molecular beam scattering studies of orbiting resonances and the determination of van der Waals potentials for H–Ne, Ar, Kr, and Xe and for H2–Ar, Kr, and Xe
// by J. Peter Toennies, Wolfgang Welz, and Günther Wolf
// The Journal of Chemical Physics 71, 614 (1979), https://doi.org/10.1063/1.438414


#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <tuple>
#include <limits>


#include "Potential.h"

namespace Scattering
{

	class Function
	{
	public:
		explicit Function(const Potential& pot) : m_pot(pot) {}

		// see 2.10 and 2.11, note that 2 m / hbar^2 is not 1, so this is not F, but 2 m / hbar^2 * F
		// the constant is 2 m / hbar^2, where m is the reduced mass
		inline double operator()(unsigned int l, double E, double position) const
		{
			const double centrifugal = l == 0 ? 0. : l * (l + 1.) / (position * position);
			const double effectivePotential = m_pot.getConstant() * m_pot(position) + centrifugal;

			return  effectivePotential - m_pot.getConstant() * E;
		}

	protected:
		const Potential& m_pot;
	};

	class Numerov
	{
		using Samples = std::tuple<double, double, double, double>;

	public:
		explicit Numerov(const Potential& pot) : function(pot) {}

		// Take the two adjacent samples needed for the backward derivative at endPoint.
		inline Samples SolveAtBoundary(double startPoint, double endPoint, unsigned int intervals,
			double startValue, double nextValue, unsigned int l, double E) const
		{
			if (intervals < 2 || !(endPoint > startPoint))
				throw std::invalid_argument("Scattering needs at least two radial intervals.");

			const double h = (endPoint - startPoint) / intervals;
			return integrate({startPoint, h, intervals - 1, intervals, endPoint}, startValue, nextValue, l, E);
		}

		// The first sample is 'steps' advances beyond the second seed. For
		// general two-point matching, advance at least delta to the next sample.
		inline Samples SolveSchrodinger(double startPoint, double startValue, double nextPoint, double nextValue,
			unsigned int l, double E, unsigned int steps, double delta) const
		{
			const double h = nextPoint - startPoint;
			if (!(h > 0.) || !std::isfinite(h) || !std::isfinite(delta))
				throw std::invalid_argument("Invalid Numerov sample spacing.");

			// Subtracting the seed radii can make an exact multiple of h look
			// slightly too long. Allow for that uncertainty before rounding up.
			const double ratio = delta / h;
			const double nearest = std::round(ratio);
			const double error = std::numeric_limits<double>::epsilon() *
				(std::abs(startPoint) + std::abs(nextPoint) + h);
			const double gap = std::abs(delta - nearest * h) <= nearest * error ? nearest : std::ceil(ratio);
			if (gap > std::numeric_limits<unsigned int>::max())
				throw std::out_of_range("Numerov sample spacing is too large.");

			const std::uint64_t first = 1ULL + steps;
			const std::uint64_t last = first + (gap > 1. ? static_cast<unsigned int>(gap) : 1U);
			return integrate({startPoint, h, first, last, startPoint + last * h}, startValue, nextValue, l, E);
		}

		inline double getValue(unsigned int l, double E, double pos) const
		{
			return function(l, E, pos);
		}

	private:
		struct Grid
		{
			double start, h;
			std::uint64_t first, last;
			double end;
		};

		inline Samples integrate(const Grid& grid, double startValue, double nextValue, unsigned int l, double E) const
		{
			const double h2 = grid.h * grid.h;

			// The caller supplies u at both points. Transform both seeds to w.
			const double w0 = startValue == 0. ? 0. : (1. - h2 / 12. * function(l, E, grid.start)) * startValue;
			double funcVal = function(l, E, grid.start + grid.h);
			double solution = nextValue;
			double w = (1. - h2 / 12. * funcVal) * solution;
			double dw = w - w0;

			// Both samples belong to one sweep. Carry the first difference across them.
			const auto advance = [&](double position)
			{
				dw += h2 * solution * funcVal;
				w += dw;
				funcVal = function(l, E, position);
				solution = getU(w, funcVal, h2);
			};

			for (std::uint64_t i = 2; i <= grid.first; ++i)
				advance(grid.start + i * grid.h);

			const double firstValue = solution;
			for (std::uint64_t i = grid.first + 1; i < grid.last; ++i)
				advance(grid.start + i * grid.h);
			advance(grid.end);

			return {grid.start + grid.first * grid.h, firstValue, grid.end, solution};
		}

	protected:
		// 2.13
		static inline double getU(double w, double funcVal, double h2)
		{
			return w / (1. - h2 / 12. * funcVal);
		}

		Function function;
	};

}

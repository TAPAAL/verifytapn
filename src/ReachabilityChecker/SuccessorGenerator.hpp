#ifndef SUCCESSORGENERATOR_HPP_
#define SUCCESSORGENERATOR_HPP_

#include "../Core/TAPN/TimedArcPetriNet.hpp"
#include "Successor.hpp"
#include "../Core/VerificationOptions.hpp"
#include "../Core/SymbolicMarking/MarkingFactory.hpp"

#include <algorithm>
#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <vector>

namespace VerifyTAPN {
	class SymbolicMarking;

	class SuccessorGenerator {
	public:
	    SuccessorGenerator(const TAPN::TimedArcPetriNet & tapn, const MarkingFactory & factory, const VerificationOptions & options, unsigned int tokensInInitialMarking)
	        : tapn(tapn), factory(factory), arcsArray(tapn.GetNumberOfConsumingArcs()),
	          transitionStatistics(tapn.GetNumberOfTransitions()), options(options),
	          tokensPerArc(options.GetKBound()), maxUsedTokens(tokensInInitialMarking)
	    {
	        if (tokensPerArc != 0 && arcsArray.size() > tokenIndices.max_size() / tokensPerArc)
	            throw std::length_error("Token index matrix is too large");
	        tokenIndices.resize(arcsArray.size() * tokensPerArc);
	    }

	    virtual ~SuccessorGenerator() = default;

	    void GenerateDiscreteTransitionsSuccessors(const SymbolicMarking & marking, std::vector<VerifyTAPN::Successor> & succ);
	public:
	    void Print(std::ostream & out) const;
	    void PrintTransitionStatistics(std::ostream & out) const;
	public:
	    inline void ClearAll()
	    {
	        ClearArcsArray();
	        ClearTokenIndices();
	    }

	    inline void ClearArcsArray()
	    {
	        std::fill(arcsArray.begin(), arcsArray.end(), 0);
	    }

	    inline void ClearTransitionsArray() {
	        std::fill(transitionStatistics.begin(), transitionStatistics.end(), 0);
	    }

	    inline void ClearTokenIndices()
	    {
	        std::fill(tokenIndices.begin(), tokenIndices.end(), 0);
	    }

	    unsigned int MaxUsedTokens() const
	    {
	    	return maxUsedTokens;
	    }
	private:
	    void CollectArcsAndAppropriateTokens(const TAPN::TimedTransition::Vector & transitions, const SymbolicMarking *marking);
	    void GenerateSuccessors(const TAPN::TimedTransition::Vector & transitions, const SymbolicMarking *marking, std::vector<Successor> & succ);
	    void GenerateSuccessorForCurrentPermutation(const TAPN::TimedTransition & currTransition, const unsigned int *indices, const unsigned int currTransitionIndex, const unsigned int presetSize, const SymbolicMarking *marking, std::vector<Successor> & succ);
	private:
	    bool IsTransitionEnabled(const TAPN::TimedTransition& transition, const SymbolicMarking* marking, unsigned int currTransitionIndex, unsigned int presetSize) const;
	    void UpdateArcInfo(const SymbolicMarking *marking, int currInputPlaceIndex, const TAPN::TimeInterval & ti, unsigned int & currInputArcIdx);

	    void MakeIdentity(IndirectionTable& mapping, unsigned int size) const;
	    void UpdateTraceMapping(IndirectionTable& mapping, unsigned int tokenToRemove) const;
	private:
	    std::size_t TokenOffset(std::size_t arc, std::size_t column) const
	    {
	        if (arc >= arcsArray.size() || column >= tokensPerArc)
	            throw std::out_of_range("Token index outside arc row");
	        return arc * tokensPerArc + column;
	    }

	    const TAPN::TimedArcPetriNet& tapn;
		const MarkingFactory& factory;
		std::vector<unsigned int> arcsArray;
		std::vector<unsigned int> transitionStatistics;
		const VerificationOptions& options;
		const std::size_t tokensPerArc;
		std::vector<int> tokenIndices;
		unsigned int maxUsedTokens;
	};

	inline std::ostream& operator<<(std::ostream& out, const VerifyTAPN::SuccessorGenerator& succGen)
	{
		succGen.Print( out );
		return out;
	}
}
#endif /* SUCCESSORGENERATOR_HPP_ */

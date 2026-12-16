//
// TODO This file will replace iir-coefficients.h
//

#ifndef BACKGROUND_SOUND_COEFFICIENTS_H
#define BACKGROUND_SOUND_COEFFICIENTS_H

#include <array>
#include <stdexcept>
#include <type_traits>
#include <limits>

namespace org::simple::dsp::iir
{
    /**
     * The maximum order for coefficient sets and filters.
     */
    static constexpr unsigned MAX_ORDER = 32;

    template <unsigned O>
    class OrderMetrics
    {
    public:
        static_assert(O > 0 && O <= MAX_ORDER);
        static constexpr unsigned ORDER = O;
        static constexpr unsigned HISTORY = ORDER;
        static constexpr size_t HISTORY_ALLOC = HISTORY * 2;
        static constexpr unsigned COEFFICIENTS = ORDER + 1;
        static constexpr size_t COEFFICIENTS_ALLOC = 2 * COEFFICIENTS;
    };

    enum class AccessMode { UNCHECKED, CHECKED, THROW };

    template <typename Data, unsigned O, bool isHistory, AccessMode setMode = AccessMode::CHECKED, AccessMode getMode =
                  AccessMode::CHECKED>
    class OrderContainer : public OrderMetrics<O>
    {
        using Metrics = OrderMetrics<O>;
        static constexpr unsigned COUNT = isHistory ? Metrics::HISTORY : Metrics::COEFFICIENTS;
        static constexpr size_t ALLOC = isHistory ? Metrics::HISTORY_ALLOC : Metrics::COEFFICIENTS_ALLOC;

        std::array<Data, ALLOC> data_;

        static constexpr unsigned getXIndex(const unsigned index) noexcept
        {
            return index;
        }

        static constexpr unsigned getYIndex(const unsigned index) noexcept
        {
            return COUNT + index;
        }

    public:
        static constexpr unsigned order() noexcept { return Metrics::ORDER; }

        Data getX(const unsigned index) const noexcept requires(getMode != AccessMode::THROW)
        {
            if constexpr (getMode == AccessMode::UNCHECKED)
            {
                return data_[getXIndex(index)];
            }
            else if (index < COUNT)
            {
                return data_[getXIndex(index)];
            }
            return 0;
        }

        Data getX(const unsigned index) const requires(getMode == AccessMode::THROW)
        {
            if (index < COUNT)
            {
                return data_[getXIndex(index)];
            }
            throw std::out_of_range(
                "OrderContainer<" + std::to_string(order()) + ">.getX(" + std::to_string(index) + ")");
        }

        Data getY(const unsigned index) const noexcept requires(getMode != AccessMode::THROW)
        {
            if constexpr (getMode == AccessMode::UNCHECKED)
            {
                return data_[getYIndex(index)];
            }
            else if (index < COUNT)
            {
                return data_[getYIndex(index)];
            }
            return 0;
        }

        Data getY(const unsigned index) const requires(getMode == AccessMode::THROW)
        {
            if (index < COUNT)
            {
                return data_[getYIndex(index)];
            }

            throw std::out_of_range(
                "OrderContainer<" + std::to_string(order()) + ">.getY(" + std::to_string(index) + ")");
        }

        void setX(const int index, const Data value) requires(setMode == AccessMode::THROW)
        {
            if (index < COUNT)
            {
                data_[getXIndex(index)] = value;
            }
            throw std::out_of_range(
                "OrderContainer<" + std::to_string(order()) + ">.setX(" + std::to_string(index) + ")");
        }

        void setX(const unsigned index, const Data value) noexcept requires(setMode != AccessMode::THROW)
        {
            if constexpr (setMode == AccessMode::UNCHECKED)
            {
                data_[getXIndex(index)] = value;
            }
            else if (index < COUNT)
            {
                data_[getXIndex(index)] = value;
            }
        }

        void setY(const unsigned index, const Data value) requires(setMode == AccessMode::THROW)
        {
            if (index < COUNT)
            {
                data_[getYIndex(index)] = value;
            }
            throw std::out_of_range(
                "OrderContainer<" + std::to_string(order()) + ">.setY(" + std::to_string(index) + ")");
        }

        void setY(const unsigned index, const Data value) noexcept requires(setMode != AccessMode::THROW)
        {
            if constexpr (setMode == AccessMode::UNCHECKED)
            {
                data_[getYIndex(index)] = value;
            }
            else if (index < COUNT)
            {
                data_[getYIndex(index)] = value;
            }
        }

        template <typename T, AccessMode set1, AccessMode get1> requires(std::is_trivially_assignable_v<Data, T>)
        explicit OrderContainer(const OrderContainer<T, O, isHistory, set1, get1>& source) noexcept :
            data_(source.data_)
        {
        }

        template <typename T, AccessMode set1, AccessMode get1> requires(std::is_trivially_assignable_v<Data, T>)
        OrderContainer& operator =(const OrderContainer<T, O, isHistory, set1, get1>& source) noexcept
        {
            data_ = source.data_;
            return *this;
        }
    };

    /**
     * Describes an infinite response or "recursive" filter of order <code>O</code>.
     *
     * Given <code>x</code> as input, <code>y</code> as output,
     * <code>X</code> as input coefficients, <code>Y</code> as output coefficients,
     * and <code>n</code> as the current sample:
     * <code>
     * y[n] = X[0]*x[n] +
     *        X[1]*x[n-1] + ... + X[O]*x[n-O] -
     *       (Y[1]*y[n-1] + ... + Y[O]*y[n-O]);
     * </code>
     * @tparam Coefficient the type of coefficient, which must be floating point.
     * @tparam O the filter order.
     * @tparam setMode describes how setting values behaves.
     * @tparam getMode describes how getting values behaves.
     */
    template <typename Coefficient, unsigned O, AccessMode setMode = AccessMode::THROW, AccessMode getMode =
                  AccessMode::CHECKED>
    class BaseCoefficients;

    /**
     * Describes history samples for an infinite response or "recursive" filter of order <code>O</code>.
     *
     * See @class BaseCoefficients
     *
     * @tparam Sample the type of sample, which must be floating point.
     * @tparam O the filter order.
     * @tparam setMode describes how setting values behaves.
     * @tparam getMode describes how getting values behaves.
     */
    template <typename Sample, unsigned O, AccessMode setMode = AccessMode::CHECKED, AccessMode getMode =
                  AccessMode::CHECKED>
    class BaseHistory;

    class Filter
    {
        /**
         * Filters a single input, using the history of inputs and outputs for the
         * recursive filter. The histories will be updated with the most recent
         * values where element zero is the most recent element.
         * @tparam S The type of sample for inputs and outputs.
         * @param coefficients The filter coefficients.
         * @param history The filter history.
         * @param input The input to filter that is also inserted as first element of
         * \c in_history)
         * @return The output (filtered value), that is also inserted as first element
         * of \c out_history.
         */
        template <typename S, typename Coefficient, unsigned O, AccessMode set1, AccessMode get1, AccessMode set2,
                  AccessMode
                  get2>
        static S filter_single(const BaseCoefficients<Coefficient, O, set1, get1>& coefficients,
                               BaseHistory<S, O, set2, get2>& history,
                               const S& input);

        /**
         * Filters \c count samples of an array of input samples to an array of output
         * samples.
         * The first processed input sample and its corresponding output sample
         * are at positions @code in + order@endcode and @code out + order@endcode
         * respectively.
         * Samples before those positions are "history" and are used for calculations,
         * see BaseCoefficients.
         * Therefore, the length of both input and output arrays must be at least
         * @code count + order@endcode.
         *
         * When the block is filtered, the most recent \c order samples
         * of the inputs and outputs are moved to position zero.
         * This way, the process can be repeated after placing \c count
         * new input samples at @code in + order@endcode.
         *
         * @tparam S The input and output sample type.
         * @tparam C Coefficients value type.
         * @tparam O The filter order, inferred by the filter coefficients.
         * @tparam set1 How write to coefficients behaves, inferred from coefficients, not used.
         * @tparam get1 How read to coefficients behaves,inferred from coefficients.
         * @param coefficients The filter coefficients.
         * @param count The number of samples to filter.
         * @param in An array of input samples that is at least count + the filter
         * order long.
         * @param out An array of output samples that is at least count + the filter
         * order long.
         */
        template <typename S, typename C, unsigned O, AccessMode set1, AccessMode get1>
        static void filter_forward(const BaseCoefficients<C, O, set1, get1>& coefficients, size_t count,
                                        S* __restrict in,
                                        S* __restrict out);

        /**
         * Filters \c count samples of an array of input samples to an array of output
         * samples.
         * The first processed input sample and its corresponding output sample
         * are at positions @code in + count - 1@endcode and @code out + count - 1@endcode
         * respectively.
         * Samples beyond the those positions are "history" and are used for calculations,
         * see BaseCoefficients.
         * Processing works its way backward to position zero.
         * Therefore, the length of both input and output arrays must be at least
         * @code count + order@endcode.
         *
         * When the block is filtered, the most recent \c order samples
         * of the inputs and outputs, are moved from \c in to @code in + count@endcode.
         * This way, the process can be repeated after placing \c count
         * new input samples at @code in@endcode.
         *
         * @tparam S The input and output sample type.
         * @tparam C Coefficients value type.
         * @tparam O The filter order, inferred by the filter coefficients.
         * @tparam set1 How write to coefficients behaves, inferred from coefficients, not used.
         * @tparam get1 How read to coefficients behaves,inferred from coefficients.
         * @param coefficients The filter coefficients.
         * @param count The number of samples to filter.
         * @param in An array of input samples that is at least count + the filter
         * order long.
         * @param out An array of output samples that is at least count + the filter
         * order long.
         */
        template <typename S, typename C, unsigned O, AccessMode set1, AccessMode get1>
        static void filter_backward(const BaseCoefficients<C, O, set1, get1>& coefficients, size_t count,
                                         S* __restrict in,
                                         S* __restrict out);

    };


    template <typename Sample, unsigned O, AccessMode setMode, AccessMode getMode>
    class BaseHistory : public OrderContainer<Sample, O, true, setMode, getMode>
    {
        static_assert(std::is_floating_point_v<Sample>);
        using Super = OrderContainer<Sample, O, true, setMode, getMode>;

    public:
        template <typename T, AccessMode set1, AccessMode get1> requires(std::is_trivially_assignable_v<Sample, T>)
        explicit BaseHistory(const BaseHistory<T, O, set1, get1>& source) noexcept :
            Super(source)
        {
        }

        template <typename T, AccessMode set1, AccessMode get1> requires(std::is_trivially_assignable_v<Sample, T>)
        BaseHistory& operator =(const BaseHistory<T, O, set1, get1>& source) noexcept
        {
            Super::operator=(source);
            return *this;
        }
    };

    template <typename Coefficient, unsigned O, AccessMode setMode, AccessMode getMode>
    class BaseCoefficients : public OrderContainer<Coefficient, O, false, setMode, getMode>
    {
        static_assert(std::is_floating_point_v<Coefficient>);
        using Super = OrderContainer<Coefficient, O, false, setMode, getMode>;

    public:
        template <typename T, AccessMode set1, AccessMode get1> requires(std::is_trivially_assignable_v<Coefficient, T>)
        explicit BaseCoefficients(const BaseCoefficients<T, O, set1, get1>& source) noexcept :
            Super(source)
        {
        }

        template <typename T, AccessMode set1, AccessMode get1> requires(std::is_trivially_assignable_v<Coefficient, T>)
        BaseCoefficients& operator =(const BaseCoefficients<T, O, set1, get1>& source) noexcept
        {
            Super::operator=(source);
            return *this;
        }

        template <typename S, AccessMode set1, AccessMode get1>
        S filter_single(BaseHistory<S, O, set1, get1>& history, const S& input)
        {
            return Filter::filter_single(*this, history, input);
        }

        template <typename S>
        void filter_forward(const size_t count, S* __restrict in,
                                 S* __restrict out)
        {
            Filter::filter_forward(*this, count, in, out);
        }

        template <typename S>
        void filter_backward(const size_t count, S* __restrict in,
                                  S* __restrict out)
        {
            Filter::filter_backward(*this, count, in, out);
        }
    };

    template <typename Coefficient, unsigned O>
    using Coefficients = BaseCoefficients<Coefficient, O, AccessMode::UNCHECKED, AccessMode::UNCHECKED>;

    template <typename Sample, unsigned O>
    using History = BaseHistory<Sample, O, AccessMode::UNCHECKED, AccessMode::UNCHECKED>;

    template <typename S, typename Coefficient, unsigned O, AccessMode set1, AccessMode get1, AccessMode set2,
              AccessMode get2>
    S Filter::filter_single(const BaseCoefficients<Coefficient, O, set1, get1>& coefficients,
                            BaseHistory<S, O, set2, get2>& history, const S& input)
    {
        S Y = 0;
        S xN0 = input;
        S yN0 = 0.0;
        size_t i, j;
        for (i = 0, j = 1; i < O; i++, j++)
        {
            const S xN1 = history.getX(i);
            const S yN1 = history.getY(i);
            history.setX(i, xN0);
            xN0 = xN1;
            history.setY(i, Y);
            Y = yN1;
            yN0 += xN1 * coefficients.getX(j) + yN1 * coefficients.getY(j);
        }
        yN0 += coefficients.getX(0) * input;

        history.setY(0, yN0);

        return yN0;
    }

    template <typename S, typename C, unsigned O, AccessMode set1, AccessMode get1>
    void Filter::filter_forward(const BaseCoefficients<C, O, set1, get1>& coefficients, const size_t count,
                                     S* __restrict in, S* __restrict out)
    {
        constexpr auto ORDER = coefficients.order();
        const size_t end = count + ORDER;
        for (size_t n = ORDER; n < end; ++n)
        {
            S yN = coefficients.getX(0) * in[n];
            for (size_t j = 1; j <= ORDER; j++)
            {
                yN += in[n - j] * coefficients.getX(j) + out[n - j] * coefficients.getY(j);
            }
            out[n] = yN;
        }
        std::copy(in + count, in + end, in);
        std::copy(out + count, out + end, out);
    }

    template <typename S, typename C, unsigned O, AccessMode set1, AccessMode get1>
    void Filter::filter_backward(const BaseCoefficients<C, O, set1, get1>& coefficients, const size_t count,
                                      S* __restrict in, S* __restrict out)
    {
        constexpr auto ORDER = coefficients.order();

        for (size_t n = count - 1, i = 0; i < count; --n, --i)
        {
            S yN = coefficients.getX(0) * in[n];
            for (size_t j = 1; j <= ORDER; j++)
            {
                yN += in[n + j] * coefficients.getX(j) + out[n + j] * coefficients.getY(j);
            }
            out[n] = yN;
        }
        std::copy(in, in + ORDER, in + count);
        std::copy(out, out + ORDER, out + count);
    }

}

#endif //BACKGROUND_SOUND_COEFFICIENTS_H

#include <cassert>

/**
  @brief A dynamic variant container for a value, or an error value.
 */
template<class T, class ErrorType>
class Expected
{
public:
    /**
      @brief Forward arguments to T's constructor (not error).
     */
    template<class... Args>
    Expected(Args&&...valueArgs)
        : mValue{std::forward<Args>(valueArgs)...}, mIsError{false}
    {
    }

    ~Expected ()
    {
        destruct ();
    }

    /**
       @brief Construct the error from to an error rvalue (error).
       @param error The error.
     */
    Expected(ErrorType &&error)
        : mError{std::move (error)}, mIsError{true}
    {
    }

    // Disallow copy.
    Expected &operator = (const Expected &expected) = delete;

    Expected(Expected &&expected)
        : mIsError{expected.mIsError}
    {
        if (mIsError)
            mError = std::move (expected.mError);
        else
            mValue = std::move (expected.mValue);
    }

    Expected &operator = (Expected &&expected)
    {
        destruct ();

        if (mIsError)
            mError = std::move (expected.mError);
        else
            mValue = std::move (expected.mValue);

        return *this;
    }

    operator bool () const
    {
        return !mIsError;
    }

    bool isError() const
    {
        return mIsError;
    }

    const ErrorType &getError() const
    {
        assert(mIsError);
        return mError;
    }

    const T &get() const
    {
        assert (!mIsError);
        return mValue;
    }

private:
    /**
      @brief According to the current status (error|not error),
             descturct the current active value.
      */
    void destruct() {
        if (mIsError)
            mError.~ErrorType();
        else
            mValue.~T();
    }

    /**
       @brief An union, holds the value, or the error.
     */
    union {
         T mValue;
         ErrorType mError;
    };

    /**
       @brief mIsError Specify whether we're holding a error
              or T.
     */
    bool mIsError;
};

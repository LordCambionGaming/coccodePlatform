#pragma once
namespace lordcambion
{
    template <typename T>
	class Singleton;
}

// Singleton semplice: una sola istanza condivisa.
template <typename T>
class lordcambion::Singleton 
{
    private:
        
        static T* _instance;

    protected:

        // Creazione e distruzione passano dal Singleton.
        Singleton() = default;
        virtual ~Singleton() = default;

    public:

        // Accesso all'unica istanza.
        static T* instance()
        {
            if (!_instance)
                _instance = new T();
            return _instance;
        }

        // Sostituisce l'istanza, per esempio nei test.
        static void setInstance(T* newInstance) 
        {
            uninstance();
            _instance = newInstance;
        }

        static void uninstance()
        {
            if (_instance)
                delete _instance;
            _instance = nullptr;
        }

        // Niente copie: l'istanza deve restare una.
        Singleton(const Singleton&) = delete;
        Singleton& operator=(const Singleton&) = delete;
};

template <typename T>
T* lordcambion::Singleton<T>::_instance = nullptr;
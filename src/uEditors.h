#ifndef UEDITOR_H
#define UEDITOR_H

#include <uTypedef.h>
#include <uConv.h>

//Dear AVR-GCC, thanks for keeping C++ interesting: every line of portable code becomes a new adventure here.
#include "uMmath.h"
//#include <cstring>	//strlen	not available on some platforms (Arduino i.e. Uno)
#include <string.h>		//strlen
#include <new>			//required for AVR-GCC

namespace sdds{
	namespace textDisplaySpike{
		/**
		 * @brief TeditorBase base class for all editors
		 */
		class TeditorBase{
			protected:
				int FdisplayWidth;    // width available for us
				Tdescr* Fdescr;
				bool FeditDone = false;
			public:
				virtual void init(Tdescr* _descr, int _displayWidth){
					Fdescr = _descr;
					FdisplayWidth = _displayWidth;
				}

				virtual void keyLeft() {}; 
				virtual void keyRight() {}; 
				virtual void keyUp() = 0; 
				virtual void keyDown() = 0; 
				virtual void keyEnter(){ }; 
				virtual void keyEsc(){ FeditDone = true; }; 
				virtual int displayCursorPos() = 0;
				/** the value being edited as text, in _buf or (enum names) in the enum table */
				virtual const char* getDisplayString(sdds::conv::Tbuf& _buf) = 0;
				bool editDone(){ return FeditDone; }
		};

		/**
		 * @brief TenumEditor editor for enum types
		 */
		class TenumEditor : public TeditorBase{
			void keyUp() override {
				if (FordVal <= 0) return;
				FordVal--;
			}; 

			void keyDown() override { 
				if (FordVal+1 >= FenCnt) return;
				FordVal++;
			}

			void keyEnter() override {
				memcpy(Fdescr->pValue(),&FordVal,Fdescr->valSize()); 
				Fdescr->signalEvents();
			}

			int displayCursorPos() override { return FdisplayWidth-1; }; 

			const char* getDisplayString(sdds::conv::Tbuf&) override {
				auto it = static_cast<TenumBase*>(Fdescr)->enumInfo().iterator;
				const char* enStr = "";
				for (dtypes::uint32 i=0;i<=FordVal;i++)
					enStr = it.next();
				return enStr;
			};

			dtypes::uint32 FordVal;
			dtypes::uint32 FenCnt;
			public:
				void init(Tdescr* _enum, int _dispWidth) override{
					TeditorBase::init(_enum,_dispWidth);
					FordVal = 0;
					memcpy(&FordVal,_enum->pValue(),_enum->valSize());
					FenCnt = 0;
					auto it = static_cast<TenumBase*>(Fdescr)->enumInfo().iterator;
					while (it.hasNext()){
						FenCnt++;
						it.next();
					}
				}
		};

		template <typename T>
		constexpr int countDigits(T num, int digits = 0) {
			return (num > 0) ? countDigits(num / 10, digits + 1) : digits;
		}

		template <typename T>
		constexpr int maxDecimalDigits() {
			return countDigits(dtypes::high<T>());
		}

		/**
		 * @brief TintEditor Editor for integer Types
		 * 
		 * @tparam TdescrType
		 */
		template <class TdescrType>
		class TintEditor : public TeditorBase{

			typedef typename TdescrType::dtype TworkInteger;
			constexpr static auto MAX_VALUE = dtypes::high<TworkInteger>();
			constexpr static auto MIN_VALUE = dtypes::low<TworkInteger>();
			constexpr static auto MAX_DIGITS = maxDecimalDigits<TworkInteger>();

			void keyLeft() override { moveCursorLeft(); }; 
			void keyRight() override { moveCursorRight(); }; 
			void keyUp() override { increaseDigit(); }; 
			void keyDown() override { decreaseDigit(); }; 
			void keyEnter() override{
				*static_cast<TdescrType*>(Fdescr) = Fint;
			}
			
			int displayCursorPos() override{
				return FdisplayWidth - FcursorPos - 1;
			};

			const char* getDisplayString(sdds::conv::Tbuf& _buf) override{
				if (Fdescr->showOption() == sdds::opt::showHex)
					return sdds::conv::hexToText(_buf,&Fint,sizeof(Fint));
				if (Fdescr->showOption() == sdds::opt::showBin)
					return sdds::conv::binToText(_buf,&Fint,sizeof(Fint));
				return sdds::conv::numberToText(_buf,Fint);
			};

			TworkInteger Fint;
			int FcursorPos = 0;
			int FmaxCursorPos;

			public:
				void init(Tdescr* _d, const int _displayWith) override{
					TeditorBase::init(_d,_displayWith);
					FdisplayWidth = _displayWith;
					Fdescr = _d;
					Fint = *static_cast<TdescrType*>(_d);
					if (Fdescr->showOption() == sdds::opt::showHex)
						FmaxCursorPos = Fdescr->valSize()*2-1;
					else if (Fdescr->showOption() == sdds::opt::showBin)
						FmaxCursorPos = Fdescr->valSize()*8-1;
					else
						FmaxCursorPos = MAX_DIGITS-1;
				}

			private:
				TworkInteger getWeight(){
					switch(Fdescr->showOption()){
						case sdds::opt::showHex:
							return static_cast<TworkInteger>(mmath::pow(16, FcursorPos));
						case sdds::opt::showBin:
							return static_cast<TworkInteger>(mmath::pow(2, FcursorPos));
					}
					return static_cast<TworkInteger>(mmath::pow(10, FcursorPos));
				}

				void increaseDigit() {
					if (Fint <= MAX_VALUE - getWeight()) {
        				Fint += getWeight();
					} else {
						Fint = MAX_VALUE;
					}
				}

				void decreaseDigit() {
					if (Fint >= MIN_VALUE + getWeight()) {
        				Fint -= getWeight();
					} else {
						Fint = MIN_VALUE;
					}
				}

				void moveCursorLeft() {
					if (FcursorPos < FmaxCursorPos)
						FcursorPos++;
				}

				void moveCursorRight() {
					if (FcursorPos > 0)
						FcursorPos--;
				}

		};

		class TtimeEditor : public TeditorBase{
			int FcursorPos = 0;
			int FsecInc = 1;
			int FuSecInc = 0;
			Ttime::dtype Ftime;

			void keyLeft() override { moveCursorLeft(); }; 
			void keyRight() override { moveCursorRight(); }; 
			void keyUp() override { increaseDigit(); }; 
			void keyDown() override { decreaseDigit(); }; 
			void keyEnter() override{
				*static_cast<Ttime*>(Fdescr) = Ftime;
			}
			
			int displayCursorPos() override{
				auto cp = FcursorPos + FcursorPos/2;
				return FdisplayWidth - cp - 1;
			};

			void calcWeight(){
				switch (FcursorPos){
					case 0 :
						FsecInc = 1;
						break;
					case 1 :
						FsecInc = 10;
						break;
					case 2 :
						FsecInc = 60;
						break;
					case 3 :
						FsecInc = 600;
						break;
					case 4 :
						FsecInc = 3600;
						break;
					case 5 :
						FsecInc = 36000;
						break;
					default:
						break;
				}
			}

			void moveCursorLeft(){
				//if (FcursorPos >= 5) return;
				FcursorPos++;
				calcWeight();
			}

			void moveCursorRight(){
				if (FcursorPos <= 0)
					return;
				FcursorPos--;
				calcWeight();
			}
			
			void increaseDigit(){
				Ftime.tv_sec += FsecInc;
				Ftime.tv_usec += FuSecInc;
			}

			void decreaseDigit(){
				Ftime.tv_sec -= FsecInc;
				Ftime.tv_usec -= FuSecInc;
			}

			const char* getDisplayString(sdds::conv::Tbuf& _buf) override{
				return sdds::conv::timeToText(_buf,Ftime,Fdescr->showOption() == sdds::opt::timeRel);
			};

			public:
				void init(Tdescr* _d, int _dispWidth) override{
					TeditorBase::init(_d,_dispWidth);
					Ftime = *static_cast<Ttime*>(_d);
				}
		};

		/**
		 * @brief TfloatEditor editor for float values
		 *
		 * Up/Down add/subtract a step, Left/Right make the step 10 times larger/smaller.
		 * The cursor marks the digit of the current step (start: 1). Missing digits are
		 * shown as zeros: leading zeros for large steps, more decimals for small steps.
		 * Fixed-point display only (no scientific notation yet).
		 */
		class TfloatEditor : public TeditorBase{
			constexpr static int MAX_EXP = 8;		// largest step 10^8
			constexpr static int MAX_DECIMALS = 6;	// smallest step 10^-6
			// at most 9 digits: the scaled value fits into uint32 (converted by the FPU,
			// no software float routines as with uint64)
			constexpr static dtypes::float32 MAX_SCALED = 999999999.0f;

			dtypes::float32 Fval;
			int Fexp = 0;			// step = 10^Fexp
			int Fdecimals = 0;		// decimals shown

			static dtypes::float32 pow10(int _exp){
				dtypes::float32 r = 1;
				for (; _exp > 0; _exp--) r *= 10;
				for (; _exp < 0; _exp++) r /= 10;
				return r;
			}

			// smallest number of decimals that shows _v completely (within float precision),
			// independent of the menu format; limited to MAX_DECIMALS and 9 digits
			static int initialDecimals(dtypes::float32 _v){
				_v = mmath::abs(_v);
				for (int dec = 0; dec < MAX_DECIMALS; dec++){
					dtypes::float32 scaled = _v * pow10(dec);
					if (scaled + 0.5f > MAX_SCALED) return dec > 0 ? dec - 1 : 0;
					dtypes::float32 diff = scaled - static_cast<dtypes::float32>(static_cast<uint32_t>(scaled + 0.5f));
					if (mmath::abs(diff) <= scaled * 1.5e-7f) return dec;	// about float precision
				}
				return MAX_DECIMALS;
			}

			// fixed-point string: sign, integer digits (at least Fexp+1), '.', Fdecimals
			const char* format(sdds::conv::Tbuf& _buf, int _exp, int _decimals){
				dtypes::float32 f = mmath::abs(Fval) * pow10(_decimals) + 0.5f;
				if (f > MAX_SCALED) f = MAX_SCALED;	// too many digits: shown clipped, fits() refuses it
				uint32_t scaled = static_cast<uint32_t>(f);
				const bool negative = Fval < 0 && scaled > 0;
				char* buf = _buf.s;
				int i = sdds::conv::BUF_SIZE;
				buf[--i] = '\0';
				for (int d = 0; d < _decimals; d++){ buf[--i] = '0' + scaled % 10; scaled /= 10; }
				if (_decimals > 0) buf[--i] = '.';
				int digits = 0;
				do { buf[--i] = '0' + scaled % 10; scaled /= 10; digits++; }
				while ((scaled > 0 || digits <= _exp) && i > 1);
				if (negative) buf[--i] = '-';
				return &buf[i];
			}

			// does the display string fit with this step and number of decimals?
			bool fits(int _exp, int _decimals){
				if (mmath::abs(Fval) * pow10(_decimals) + 0.5f > MAX_SCALED || _exp + 1 + _decimals > 9) return false;
				sdds::conv::Tbuf buf;
				return static_cast<int>(strlen(format(buf,_exp,_decimals))) <= FdisplayWidth;
			}

			void roundToDecimals(){
				dtypes::float32 f = pow10(Fdecimals);
				dtypes::float32 scaled = mmath::abs(Fval) * f + 0.5f;
				if (scaled > MAX_SCALED) return;	// too large to round at this precision
				dtypes::float32 a = static_cast<dtypes::float32>(static_cast<uint32_t>(scaled)) / f;
				Fval = Fval < 0 ? -a : a;
			}

			void keyLeft() override {
				if (Fexp < MAX_EXP && fits(Fexp+1,Fdecimals)) Fexp++;
			}

			void keyRight() override {
				if (-Fexp >= MAX_DECIMALS) return;
				int dec = Fdecimals > -(Fexp-1) ? Fdecimals : -(Fexp-1);
				if (!fits(Fexp-1,dec)) return;
				Fexp--;
				Fdecimals = dec;
			}

			void keyUp() override {
				Fval += pow10(Fexp);
				roundToDecimals();
			}

			void keyDown() override {
				Fval -= pow10(Fexp);
				roundToDecimals();
			}

			void keyEnter() override{
				*static_cast<Tfloat32*>(Fdescr) = Fval;
			}

			int displayCursorPos() override{
				// characters right of the cursor digit
				int right = Fexp >= 0 ? Fexp + (Fdecimals > 0 ? Fdecimals + 1 : 0) : Fdecimals + Fexp;
				return FdisplayWidth - right - 1;
			}

			const char* getDisplayString(sdds::conv::Tbuf& _buf) override{
				return format(_buf,Fexp,Fdecimals);
			}

			public:
				void init(Tdescr* _d, int _dispWidth) override{
					TeditorBase::init(_d,_dispWidth);
					Fval = *static_cast<Tfloat32*>(_d);
					// NaN (unset) or infinite: start editing at 0
					if (Fval != Fval || Fval > 3.4e38f || Fval < -3.4e38f) Fval = 0;
					Fexp = 0;
					Fdecimals = initialDecimals(Fval);	// the value itself stays untouched
				}
		};

		/**
		 * @brief TeditorContainer SingletonContainer for all possible editors
		 * 
		 */
		class TeditorContainer {
			private:
				union Tcontainer{
					Tcontainer(){};
  					~Tcontainer(){};

					TenumEditor FenumEditor;
					TintEditor<Tuint8> Fuint8Editor;
					TintEditor<Tuint16> Fuint16Editor;
					TintEditor<Tuint32> Fuint32Editor;
					TintEditor<Tint8> Fint8Editor;
					TintEditor<Tint16> Fint16Editor;
					TintEditor<Tint32> Fint32Editor;
					TfloatEditor Ffloat32Editor;
					TtimeEditor FtimeEditor;
				};
				Tcontainer Fcontainer;
				TeditorBase* Finstance = nullptr;
			public:
				TeditorBase* getInstance(){ return Finstance; }
				void destroy(){
					if (Finstance == nullptr) return;

					Finstance->~TeditorBase(); 
					Finstance = nullptr;
				}

				TeditorBase* create(Tdescr* _d, const int _displayWidth){
					destroy();

					auto t = _d->type();
					if (t == sdds::Ttype::INT8) 
						Finstance = new (&Fcontainer.Fint8Editor) TintEditor<Tint8>;
					else if (t == sdds::Ttype::INT16) 
						Finstance = new (&Fcontainer.Fint16Editor) TintEditor<Tint16>;
					else if (t == sdds::Ttype::INT32) 
						Finstance = new (&Fcontainer.Fint32Editor) TintEditor<Tint32>;
					else if (t == sdds::Ttype::UINT8) 
						Finstance = new (&Fcontainer.Fuint8Editor) TintEditor<Tuint8>;
					else if (t == sdds::Ttype::UINT16) 
						Finstance = new (&Fcontainer.Fuint16Editor) TintEditor<Tuint16>;
					else if (t == sdds::Ttype::UINT32) 
						Finstance = new (&Fcontainer.Fuint32Editor) TintEditor<Tuint32>;
					else if (t == sdds::Ttype::ENUM) 
						Finstance = new (&Fcontainer.FenumEditor) TenumEditor;
					else if (t == sdds::Ttype::FLOAT32) 
						Finstance = new (&Fcontainer.Ffloat32Editor) TfloatEditor;
					else
						return nullptr;
					
					Finstance->init(_d,_displayWidth);
					return Finstance;
				}
		};

	}	
}

#endif //UEDITOR_H

#include <napi.h>
#include "workbook.hpp"

class WorkbookWrapper : public Napi::ObjectWrap<WorkbookWrapper> {
public:
  static Napi::Object Init(Napi::Env env, Napi::Object exports) {
    Napi::Function func = DefineClass(
      env,
      "Workbook",
      {
        InstanceMethod("setCell", &WorkbookWrapper::SetCell),
        InstanceMethod("save", &WorkbookWrapper::Save)
      }
    );

    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();

    exports.Set("Workbook", func);
    return exports;
  }

  WorkbookWrapper(const Napi::CallbackInfo& info)
    : Napi::ObjectWrap<WorkbookWrapper>(info) {
    // Nada especial por ahora
  }

private:
  Workbook workbook;

  void SetCell(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 3) {
      Napi::TypeError::New(env, "Se requieren 3 argumentos: row, col, value")
        .ThrowAsJavaScriptException();
      return;
    }

    if (!info[0].IsNumber() || !info[1].IsNumber() || !info[2].IsString()) {
      Napi::TypeError::New(env, "Tipos: (number, number, string)")
        .ThrowAsJavaScriptException();
      return;
    }

    int row = info[0].As<Napi::Number>().Int32Value();
    int col = info[1].As<Napi::Number>().Int32Value();
    std::string value = info[2].As<Napi::String>().Utf8Value();

    try {
      workbook.setCell(row, col, value);
    } catch (const std::exception& ex) {
      Napi::Error::New(env, ex.what()).ThrowAsJavaScriptException();
    }
  }

  void Save(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsString()) {
      Napi::TypeError::New(env, "Se requiere la ruta del archivo como string")
        .ThrowAsJavaScriptException();
      return;
    }

    std::string path = info[0].As<Napi::String>().Utf8Value();
    try {
      workbook.toXlsx(path);
    } catch (const std::exception& ex) {
      Napi::Error::New(env, ex.what()).ThrowAsJavaScriptException();
    }
  }

  static Napi::FunctionReference constructor;
};

Napi::FunctionReference WorkbookWrapper::constructor;

Napi::Object InitAll(Napi::Env env, Napi::Object exports) {
  return WorkbookWrapper::Init(env, exports);
}

NODE_API_MODULE(addon, InitAll)

# Regras JNI padrao para apps Android que usam KiraThorneUI_Android.h

# 1. Protege callbacks chamados pelo C++ -> Java (via GetMethodID)
-keepclassmembers class * {
    public void requestRenderFromNative();
    public void setKeyboardVisible(boolean);
    public void *FromNative(...);
}

# 2. Protege métodos native (Java -> C++) contra remoção/renomeação pelo R8
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}

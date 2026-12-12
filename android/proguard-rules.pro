# Regras JNI padrao para apps Android que usam KiraThorneUI_Android.h

# 1. Protege callbacks chamados pelo C++ -> Java (via GetMethodID)
-keepclassmembers class * {
    public void requestRenderFromNative();
    public void setKeyboardVisible(boolean);
    public void setKeepScreenOn(boolean);
    public void copyToClipboard(java.lang.String);
    public void openUrl(java.lang.String);
    public void checkGitHubUpdate(java.lang.String);
    public boolean hasStoragePermission();
    public void openStoragePermission();
    public void *FromNative(...);
}

# 2. Protege métodos native (Java -> C++) contra remoção/renomeação pelo R8
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}

# 3. Protege Activity, Service e ponte de mídia em segundo plano (quando existirem)
-keep class * extends android.app.Activity {
    public <methods>;
}
-keep class * extends android.app.Service {
    public static <methods>;
    public <methods>;
}

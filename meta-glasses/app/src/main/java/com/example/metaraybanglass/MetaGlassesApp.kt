package com.example.metaraybanglass

import android.app.Application
import com.example.metaraybanglass.device.DeviceManager

class MetaGlassesApp : Application() {

    lateinit var deviceManager: DeviceManager
        private set

    override fun onCreate() {
        super.onCreate()
        deviceManager = DeviceManager(this)
        deviceManager.register(
            appId     = BuildConfig.META_APP_ID,
            appSecret = BuildConfig.META_APP_SECRET
        )
    }
}

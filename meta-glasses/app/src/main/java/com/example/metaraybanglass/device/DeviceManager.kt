package com.example.metaraybanglass.device

import android.content.Context
import android.util.Log
import com.meta.wearable.mwdat.core.AppConfig
import com.meta.wearable.mwdat.core.MwdatClient
import com.meta.wearable.mwdat.core.WearableDevice
import com.meta.wearable.mwdat.core.DeviceDiscoveryListener
import com.meta.wearable.mwdat.core.WearableError
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

private const val TAG = "DeviceManager"

/**
 * Owns the full lifecycle of the MWDAT connection:
 *   register → discover → connect → expose device handle.
 *
 * Callers observe [connectionState]; once CONNECTED they call [device] to get the
 * handle needed by CameraStreamManager, RayBanDisplayAdapter, and AudioPipeline.
 */
class DeviceManager(context: Context) {

    // MwdatClient is the entry-point for the Meta MWDAT SDK.
    private val client: MwdatClient = MwdatClient.getInstance(context.applicationContext)

    private val _connectionState = MutableStateFlow(ConnectionState.DISCONNECTED)
    val connectionState: StateFlow<ConnectionState> = _connectionState.asStateFlow()

    private var _device: WearableDevice? = null

    /** Non-null only while [connectionState] == CONNECTED. */
    val device: WearableDevice?
        get() = _device

    // ------------------------------------------------------------------ lifecycle

    /**
     * Call once on app start.  [appId] / [appSecret] come from the Meta developer portal
     * and are stored in local.properties (never committed).
     */
    fun register(appId: String, appSecret: String) {
        client.registerApp(AppConfig(appId = appId, appSecret = appSecret))
        Log.d(TAG, "Registered app $appId with MWDAT")
    }

    /** Begins BLE scanning.  Automatically stops when a device connects. */
    fun startDiscovery() {
        _connectionState.value = ConnectionState.SCANNING
        Log.d(TAG, "Starting device discovery")

        client.startDeviceDiscovery(object : DeviceDiscoveryListener {
            override fun onDeviceFound(device: WearableDevice) {
                client.stopDeviceDiscovery()
                connect(device)
            }

            override fun onError(error: WearableError) {
                Log.e(TAG, "Discovery error: $error")
                _connectionState.value = ConnectionState.ERROR
            }
        })
    }

    private fun connect(device: WearableDevice) {
        _connectionState.value = ConnectionState.CONNECTING
        Log.d(TAG, "Connecting to ${device.name}")

        device.connect(
            onConnected = {
                _device = device
                _connectionState.value = ConnectionState.CONNECTED
                Log.d(TAG, "Connected to ${device.name}")
            },
            onDisconnected = {
                _device = null
                _connectionState.value = ConnectionState.DISCONNECTED
                Log.d(TAG, "Disconnected from ${device.name}")
            },
            onError = { err ->
                Log.e(TAG, "Connection error: $err")
                _connectionState.value = ConnectionState.ERROR
            }
        )
    }

    fun disconnect() {
        _device?.disconnect()
        _device = null
        _connectionState.value = ConnectionState.DISCONNECTED
    }
}

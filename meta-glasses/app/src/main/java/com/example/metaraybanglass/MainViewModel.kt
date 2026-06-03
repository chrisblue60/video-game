package com.example.metaraybanglass

import android.app.Application
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.example.metaraybanglass.device.ConnectionState
import com.example.metaraybanglass.device.DeviceManager
import com.example.metaraybanglass.display.MockGlassesDisplay
import com.example.metaraybanglass.display.RayBanDisplayAdapter
import com.example.metaraybanglass.perception.CameraStreamManager
import com.example.metaraybanglass.perception.CloudVisionProvider
import com.example.metaraybanglass.skill.GlassesDisplay
import com.example.metaraybanglass.skill.SkillRouter
import com.example.metaraybanglass.skills.SceneDescriber
import com.example.metaraybanglass.skills.blackjack.BlackjackTrainer
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.launch

class MainViewModel(app: Application) : AndroidViewModel(app) {

    private val deviceManager: DeviceManager = (app as MetaGlassesApp).deviceManager

    val connectionState: StateFlow<ConnectionState> = deviceManager.connectionState

    private var cameraManager: CameraStreamManager? = null
    private var skillRouter: SkillRouter? = null

    fun onPermissionsGranted() {
        viewModelScope.launch {
            deviceManager.connectionState.collect { state ->
                if (state == ConnectionState.CONNECTED) {
                    startPipeline()
                } else if (state == ConnectionState.DISCONNECTED) {
                    stopPipeline()
                }
            }
        }
        deviceManager.startDiscovery()
    }

    private fun startPipeline() {
        val device = deviceManager.device ?: return

        val display: GlassesDisplay = if (BuildConfig.DEBUG && device.isMock) {
            MockGlassesDisplay()
        } else {
            RayBanDisplayAdapter(device)
        }

        val visionProvider = CloudVisionProvider(apiKey = BuildConfig.ANTHROPIC_API_KEY)

        skillRouter = SkillRouter(
            skills = listOf(
                BlackjackTrainer(),
                SceneDescriber()
            ),
            display = display
        )

        cameraManager = CameraStreamManager(
            device = device,
            visionProvider = visionProvider,
            onSceneUpdate = { scene -> skillRouter?.route(scene) }
        ).also { it.start() }
    }

    private fun stopPipeline() {
        cameraManager?.stop()
        skillRouter?.shutdown()
        cameraManager = null
        skillRouter = null
    }

    override fun onCleared() {
        super.onCleared()
        stopPipeline()
        deviceManager.disconnect()
    }
}

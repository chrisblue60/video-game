package com.example.metaraybanglass

import android.Manifest
import android.content.pm.PackageManager
import android.os.Bundle
import android.view.View
import androidx.activity.result.contract.ActivityResultContracts
import androidx.activity.viewModels
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.lifecycleScope
import androidx.lifecycle.repeatOnLifecycle
import com.example.metaraybanglass.databinding.ActivityMainBinding
import com.example.metaraybanglass.device.ConnectionState
import kotlinx.coroutines.launch

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding
    private val viewModel: MainViewModel by viewModels()

    private val permissionLauncher = registerForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()
    ) { grants ->
        if (grants.values.all { it }) {
            viewModel.onPermissionsGranted()
        } else {
            showPermissionRationale()
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        observeConnectionState()
        checkPermissions()
    }

    private fun checkPermissions() {
        val required = arrayOf(
            Manifest.permission.CAMERA,
            Manifest.permission.RECORD_AUDIO,
            Manifest.permission.BLUETOOTH_SCAN,
            Manifest.permission.BLUETOOTH_CONNECT,
            Manifest.permission.ACCESS_FINE_LOCATION
        )
        val missing = required.filter {
            ContextCompat.checkSelfPermission(this, it) != PackageManager.PERMISSION_GRANTED
        }
        if (missing.isEmpty()) {
            viewModel.onPermissionsGranted()
        } else {
            permissionLauncher.launch(missing.toTypedArray())
        }
    }

    private fun observeConnectionState() {
        lifecycleScope.launch {
            repeatOnLifecycle(Lifecycle.State.STARTED) {
                viewModel.connectionState.collect { state ->
                    binding.statusText.text = when (state) {
                        ConnectionState.DISCONNECTED -> "Scanning for glasses…"
                        ConnectionState.SCANNING     -> "Scanning…"
                        ConnectionState.CONNECTING   -> "Connecting…"
                        ConnectionState.CONNECTED    -> "Connected"
                        ConnectionState.ERROR        -> "Connection error — restart app"
                    }
                    binding.progressBar.visibility =
                        if (state == ConnectionState.SCANNING || state == ConnectionState.CONNECTING)
                            View.VISIBLE else View.GONE
                }
            }
        }
    }

    private fun showPermissionRationale() {
        binding.statusText.text = "Camera, microphone, and Bluetooth permissions are required."
    }
}

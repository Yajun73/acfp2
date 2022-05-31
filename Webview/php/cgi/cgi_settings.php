<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "get_settings_1":
			$ret = ppython("settings::get_settings_1");
			echo json_encode($ret);
			break;
		case "set_settings_1":
			$device_port_val 		= $_GET['device_port_val'];
			$device_baudrate_val 	= $_GET['device_baudrate_val'];
			$ret = ppython("settings::set_settings_1", $device_port_val, $device_baudrate_val);
			echo $ret;
			break;
		case "set_software_upgrade":
			$up_file = 'http://10.20.22.23:8080/cfp2-dco-webview-upgrade.zip';
			$ret = ppython("settings::set_software_upgrade", $up_file);
			echo $ret;
			break;
		case "btn_get_fw_version":
			$ret = ppython("settings::btn_get_fw_version");
			echo $ret;
			break;
		case "btn_get_gui_version":
			$ret = ppython("settings::btn_get_gui_version");
			echo $ret;
			break;
		case "btn_get_evb_version":
			$ret = ppython("settings::btn_get_evb_version");
			echo $ret;
			break;
		case "btn_get_mod_info":
			$ret = ppython("settings::btn_get_mod_info");
			echo $ret;
			break;
		case "btn_get_mod_info1":
			$ret = ppython("settings::btn_get_mod_info1");
			echo $ret;
			break;
		case "btn_get_mod_dsp_info":
			$ret = ppython("settings::btn_get_mod_dsp_info");
			echo $ret;
			break;
		case "btn_get_mod_dsp_info1":
			$ret = ppython("settings::btn_get_mod_dsp_info1");
			echo $ret;
			break;
		case "btn_get_mf_version":
			$ret = ppython("settings::btn_get_mf_version");
			echo $ret;
			break;
		case "btn_get_mod_dsp_info2":
			$ret = ppython("settings::btn_get_mod_dsp_info2");
			echo $ret;
			break;


		case "dsp_erase":
			$img 		= $_GET['img'];
			$ret = ppython("settings::dsp_erase", $img);
			echo $ret;
			break;

		case "set_dsp_working_mode":
			$dsp_working_mode 		= $_GET['dsp_working_mode'];
			$ret = ppython("settings::set_dsp_working_mode", $dsp_working_mode);
			echo $ret;
			break;

		default:
			echo "null";
	}

?>
<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "btn_get_tartget":
			$ret = ppython("cdm::btn_get_tartget");
			echo $ret;
		  	break;

		case "btn_set_tartget":
			$target_set_p1 	= $_GET['target_set_p1'];
			$ret = ppython("cdm::btn_set_tartget", $target_set_p1);
			echo $ret;
		  	break;

		case "btn_get_service":
			$ret = ppython("cdm::btn_get_service");
			echo $ret;
		  	break;

		case "btn_set_service":
			$service_set_p1 	= $_GET['service_set_p1'];
			$ret = ppython("cdm::btn_set_service", $service_set_p1);
			echo $ret;
		  	break;

		case "btn_get_reg":
			$reg_p1 	= $_GET['reg_p1'];
			$ret = ppython("cdm::btn_get_reg", $reg_p1);
			echo $ret;
		  	break;

		case "btn_set_reg":
			$reg_p1 	= $_GET['reg_p1'];
			$ret = ppython("cdm::btn_set_reg", $reg_p1);
			echo $ret;
		  	break;

		case "btn_get_power":
			$ret = ppython("cdm::btn_get_power");
			echo $ret;
		  	break;

		case "btn_set_power":
			$power_set_p1 	= $_GET['power_set_p1'];
			$ret = ppython("cdm::btn_set_power", $power_set_p1);
			echo $ret;
		  	break;

		case "btn_get_peak_detector":
			$peak_detector_get_p1 	= $_GET['peak_detector_get_p1'];
			$ret = ppython("cdm::btn_get_peak_detector", $peak_detector_get_p1);
			echo $ret;
		  	break;

		case "btn_get_gain":
			$gain_get_p1 	= $_GET['gain_get_p1'];
			$ret = ppython("cdm::btn_get_gain", $gain_get_p1);
			echo $ret;
		  	break;

		case "btn_set_gain":
			$gain_set_p0 	= $_GET['gain_set_p0'];
			$gain_set_p1 	= $_GET['gain_set_p1'];
			$gain_set_p2 	= $_GET['gain_set_p2'];
			$gain_set_p3 	= $_GET['gain_set_p3'];
			$ret = ppython("cdm::btn_set_gain", $gain_set_p0, $gain_set_p1, $gain_set_p2, $gain_set_p3);
			echo $ret;
		  	break;

		case "btn_get_pkctl":
			$pkctl_get_p1 	= $_GET['pkctl_get_p1'];
			$ret = ppython("cdm::btn_get_pkctl", $pkctl_get_p1);
			echo $ret;
		  	break;

		case "btn_set_pkctl":
			$pkctl_set_p1 	= $_GET['pkctl_set_p1'];
			$pkctl_set_p2 	= $_GET['pkctl_set_p2'];
			$ret = ppython("cdm::btn_set_pkctl", $pkctl_set_p1, $pkctl_set_p2);
			echo $ret;
		  	break;

		case "btn_get_squelch":
			$squelch_get_p1 	= $_GET['squelch_get_p1'];
			$ret = ppython("cdm::btn_get_squelch", $squelch_get_p1);
			echo $ret;
		  	break;

		case "btn_set_squelch":
			$squelch_set_p1 	= $_GET['squelch_set_p1'];
			$squelch_set_p2 	= $_GET['squelch_set_p2'];
			$ret = ppython("cdm::btn_set_squelch", $squelch_set_p1, $squelch_set_p2);
			echo $ret;
		  	break;

		case "btn_get_squelch_all":
			$ret = ppython("cdm::btn_get_squelch_all");
			echo $ret;
		  	break;

		case "btn_set_squelch_all":
			$squelch_all_set_p1 	= $_GET['squelch_all_set_p1'];
			$ret = ppython("cdm::btn_set_squelch_all", $squelch_all_set_p1);
			echo $ret;
		  	break;

		case "btn_get_temperature":
			$ret = ppython("cdm::btn_get_temperature");
			echo $ret;
		  	break;

		default:
			echo "null";
	}

?>
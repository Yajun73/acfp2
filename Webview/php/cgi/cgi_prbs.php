<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		//network size----------------------------------------------------------------------
		//0.
		case "btn_get_lpb":
			$ret = ppython("prbs::btn_get_lpb");
			echo $ret;
		  	break;
		case "btn_set_lpb":
			$lpb_status 	= $_GET['lpb_status'];
			$ret = ppython("prbs::btn_set_lpb", $lpb_status);
			echo $ret;
			  break;
		//1.
		case "btn_get_tpge":
			$ret = ppython("prbs::btn_get_tpge");
			echo $ret;
		  	break;
		case "btn_set_tpge":
			$tpge_status 	= $_GET['tpge_status'];
			$ret = ppython("prbs::btn_set_tpge", $tpge_status);
			echo $ret;
			  break;

		//2.
		case "btn_get_tpp":
			$ret = ppython("prbs::btn_get_tpp");
			echo $ret;
		  	break;
		case "btn_set_tpp":
			$tpp_status 	= $_GET['tpp_status'];
			$ret = ppython("prbs::btn_set_tpp", $tpp_status);
			echo $ret;
			  break;

		//3.
		case "btn_get_rpce":
			$ret = ppython("prbs::btn_get_rpce");
			echo $ret;
		  	break;
		case "btn_set_rpce":
			$rpce_status 	= $_GET['rpce_status'];
			$ret = ppython("prbs::btn_set_rpce", $rpce_status);
			echo $ret;
			  break;

		//4.
		case "btn_get_rpp":
			$ret = ppython("prbs::btn_get_rpp");
			echo $ret;
		  	break;
		case "btn_set_rpp":
			$rpp_status 	= $_GET['rpp_status'];
			$ret = ppython("prbs::btn_set_rpp", $rpp_status);
			echo $ret;
			  break;

		//5.
		case "btn_get_nlpdbc":
			$ret = ppython("prbs::btn_get_nlpdbc");
			echo $ret;
		  	break;

		//6.
		case "btn_get_nlnprec":
			$ret = ppython("prbs::btn_get_nlnprec");
			echo $ret;
		  	break;

		//7.
		case "btn_get_fcbcopi":
			$ret = ppython("prbs::btn_get_fcbcopi");
			echo $ret;
		  	break;

		//8.
		case "btn_get_fuccopi":
			$ret = ppython("prbs::btn_get_fuccopi");
			echo $ret;
			break;
		
		//9.
		case "btn_get_rx_lol":
			$ret = ppython("prbs::btn_get_rx_lol");
			echo $ret;
			break;
		//10.
		case "btn_get_ber":
			#$ret = ppython("prbs::btn_get_ber");

			echo $ret;
			break;
		//11.
		case "btn_start_ber":

			
			echo $ret;
			break;
			



		 //host size----------------------------------------------------------------------
		//0.
		case "btn_get_host_lpb":
			$ret = ppython("prbs::btn_get_host_lpb");
			echo $ret;
		  	break;
		case "btn_set_host_lpb":
			$lpb_status 	= $_GET['lpb_status'];
			$ret = ppython("prbs::btn_set_host_lpb", $lpb_status);
			echo $ret;
			  break;
		 //1.
		case "btn_get_host_rpp":
			$ret = ppython("prbs::btn_get_host_rpp");
			echo $ret;
		  	break;
		case "btn_set_host_rpp":
			$host_rpp_status 	= $_GET['host_rpp_status'];
			$ret = ppython("prbs::btn_set_host_rpp", $host_rpp_status);
			echo $ret;
			  break;

		//2.
		case "btn_get_host_rpce":
			$ret = ppython("prbs::btn_get_host_rpce");
			echo $ret;
		  	break;
		case "btn_set_host_rpce":
			$host_rpce_status 	= $_GET['host_rpce_status'];
			$ret = ppython("prbs::btn_set_host_rpce", $host_rpce_status);
			echo $ret;
			  break;

		//3.
		case "btn_get_host_tpp":
			$ret = ppython("prbs::btn_get_host_tpp");
			echo $ret;
		  	break;
		case "btn_set_host_tpp":
			$host_tpp_status 	= $_GET['host_tpp_status'];
			$ret = ppython("prbs::btn_set_host_tpp", $host_tpp_status);
			echo $ret;
			  break;

		//4.
		case "btn_get_host_tpge":
			$ret = ppython("prbs::btn_get_host_tpge");
			echo $ret;
		  	break;
		case "btn_set_host_tpge":
			$host_tpge_status 	= $_GET['host_tpge_status'];
			$ret = ppython("prbs::btn_set_host_tpge", $host_tpge_status);
			echo $ret;
			  break;

		//5.
		case "btn_get_host_chlpdb":
			$ret = ppython("prbs::btn_get_host_chlpdb");
			echo $ret;
		  	break;

		//6.
		case "btn_get_host_hl0pec":
			$ret = ppython("prbs::btn_get_host_hl0pec");
			echo $ret;
			  break;
		
		//7.
		case "btn_get_host_tx_lol":
			$ret = ppython("prbs::btn_get_host_tx_lol");
			echo $ret;
			break;

		case "btn_get_host_channel_1_pre_fec_ber":
			$ret = ppython("prbs::btn_get_host_channel_1_pre_fec_ber");
			echo $ret;
			break;

		case "btn_get_host_channel_2_pre_fec_ber":
			$ret = ppython("prbs::btn_get_host_channel_2_pre_fec_ber");
			echo $ret;
			break;

		case "btn_ber_opt1":
			$ret = ppython("prbs::btn_ber_opt1");
			echo $ret;
			break;

		case "btn_ber_opt2":
			$ret = ppython("prbs::btn_ber_opt2");
			echo $ret;
			break;

		case "btn_ber_opt3":
			$ret = ppython("prbs::btn_ber_opt3");
			echo $ret;
			break;

		case "btn_get_pre_fec_ber":
			$ret = ppython("prbs::btn_get_pre_fec_ber");
			echo $ret;
			break;

		case "btn_get_dsp_post_fec":
			$ret = ppython("prbs::btn_get_dsp_post_fec");
			echo $ret;
			break;

		case "btn_get_pre_fec_ber":
			$ret = ppython("prbs::btn_get_pre_fec_ber");
			echo $ret;
			break;

		default:
			echo "null";
	}

?>